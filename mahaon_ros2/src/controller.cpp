#include "mahaon/controller.h"
#include "mahaon/mahaon.h"
#include <boost/process/v2/stdio.hpp>
#include <filesystem>

Controller::Controller(boost::asio::io_context &io_context)
    : m_rosBridge(io_context)
    , m_webServer(io_context, 8081)
    , m_motionController(io_context, "/dev/ttyAMA0", 115200)
    , m_lidarDriver(io_context)
    , m_slamLauncher(io_context)
    // , m_stateEstimator(io_context)
    , m_camera("imx415")
    , m_tws("/dev/tws", io_context)
    , m_gps(io_context, "/dev/ttyAMA3")
{
    // ros bridge
    m_rosBridge.onScanReceived([this](const sensor_msgs::msg::LaserScan::SharedPtr laser_scan) {
        std::vector<uint8_t> buffer;
        BufWriter writer(buffer);
        writer << MSG_ID_SCAN_RECEIVED << laser_scan->ranges.size();
        for (size_t i = 0; i < laser_scan->ranges.size(); ++i) {
            float angle = laser_scan->angle_min + i * laser_scan->angle_increment;
            float x =  laser_scan->ranges.at(i) * cos(angle);
            float y = -laser_scan->ranges.at(i) * sin(angle);
            writer << x << y;
        }
        m_webServer.send(buffer);
        m_navigator.updateObstacles(laser_scan);
        // m_laserScanMatcher.newScan(laser_scan);
    });
    // m_rosBridge.onLaserOdomChanged(std::bind_front(&StateEstimator::setLaserOdom, &m_stateEstimator));
    m_rosBridge.onPositionChanged([this](double x, double y, double yaw) {
        m_pos.x = x;
        m_pos.y = y;
        m_pos.yaw = yaw;
        m_webServer.send(MSG_ID_LOCAL_POSITION_CHANGED, float(x), float(y), float(yaw));
        m_navigator.updatePos(x, y, yaw);
    });
    m_rosBridge.onMapUpdated([this](const nav_msgs::msg::OccupancyGrid::SharedPtr map) {
        std::vector<uint8_t> buffer;
        BufWriter writer(buffer);
        writer << MSG_ID_MAP_UPDATED
               << map->info.width << map->info.height << map->info.resolution
               << map->info.origin.position.x << map->info.origin.position.y
               << uint32_t(map->data.size());
        for (auto &cell : map->data) writer << cell;
        m_webServer.send(buffer);
        m_navigator.updateMap(map);
    });
    // m_rosBridge.onCmdVelReceived([this](double lin_vel, double ang_vel) {
    //     setTwist(lin_vel, ang_vel);
    // });
    m_rosBridge.onPlanChanged([this](const std::vector<float> &path) {
        std::vector<uint8_t> buffer;
        BufWriter writer(buffer);
        writer << MSG_ID_WAYPOINTS_UPDATED << uint32_t(path.size() / 2);
        for (auto &point : path) writer << point;
        m_webServer.send(buffer);

        m_navigator.clearWaypoints();
        for (size_t i = 0; i < path.size(); i += 2) m_navigator.addWaypoint(path.at(i), path.at(i+1));
    });

    // server
    m_webServer.onMessageReceived([this, &io_context](std::vector<uint8_t> &&msg) {
        // std::cout << "msg received" << std::endl;
        uint8_t cmd;
        BufReader reader(msg);
        reader >> cmd;
        switch (cmd) {
        case MSG_ID_SET_MOVE_PARAMS: {
            uint16_t stick_1_x, stick_1_y, stick_2_x, stick_2_y;
            reader >> stick_1_x >> stick_1_y >> stick_2_x >> stick_2_y;
            // std::cout << "[сontroller] stick_1_x: "
            //           << stick_1_x << ", stick_1_y: " << stick_1_y << ", stick_2_x: "
            //           << stick_2_x << ", stick_2_y: " << stick_2_y << std::endl;
            std::vector<uint8_t> data;
            PacketBuilder packetBuilder(data);
            packetBuilder.begin();
            packetBuilder << MSG_ID_SET_MOVE_PARAMS << stick_1_x << stick_1_y << stick_2_x << stick_2_y;
            packetBuilder.end();

            m_motionController.send(data);
            break;
        }
        case MSG_ID_SET_MOTOR_PWM: {
            int16_t left_motor_val, right_motor_val;
            reader >> left_motor_val >> right_motor_val;
            // std::cout << left_motor_val << " " << right_motor_val << std::endl;
            if (m_navigator.goalReached()) setMotorPwm(left_motor_val, right_motor_val);
            break;
        }
        case MSG_ID_SET_SPEEDS: {
            float lin_vel, ang_vel;
            reader >> lin_vel >> ang_vel;
            // std::cout << "[сontroller] lin_vel: " << lin_vel << ", ang_vel: " << ang_vel << std::endl;
            if (m_navigator.goalReached()) m_navigator.setTwistPersent(lin_vel, ang_vel);
            break;
        }
        case MSG_ID_SET_WAYPOINT: {
            bool relative;
            float x, y, yaw;
            reader >> x >> y >> yaw >> relative;
            // std::cout << x << " " << y << " " << yaw << std::endl;

            // относительная позиция
            double target_x = x;
            double target_y = y;
            if (relative) {
                target_x = m_pos.x + x * cos(m_pos.yaw) - y * sin(m_pos.yaw);
                target_y = m_pos.y + x * sin(m_pos.yaw) + y * cos(m_pos.yaw);
            }
            // m_goalReached = false;
            // m_rosBridge.addWaypoint(target_x, target_y, yaw);
            m_navigator.setWaypoint(target_x, target_y);
            // m_rosBridge.plan(target_x, target_y, yaw);
            break;
        }
        case MSG_ID_ADD_WAYPOINT: {
            bool relative;
            float x, y, yaw;
            reader >> x >> y >> yaw >> relative;
            double target_x = x;
            double target_y = y;
            if (relative) {
                target_x = m_pos.x + x * cos(m_pos.yaw) - y * sin(m_pos.yaw);
                target_y = m_pos.y + x * sin(m_pos.yaw) + y * cos(m_pos.yaw);
            }
            m_navigator.addWaypoint(target_x, target_y);
            break;
        }
        case MSG_ID_CLEAR_WAYPOINTS:
            m_navigator.clearWaypoints();
            break;
        case MSG_ID_START_BUILDING_MAP:
            // std::cout << "[сontroller] MSG_ID_START_BUILDING_MAP" << std::endl;
            m_slamLauncher.start(SlamLauncher::MAPPING, m_pos.x, m_pos.y, m_pos.yaw);
            break;
        case MSG_ID_FINISH_BUILDING_MAP:
            // std::cout << "[сontroller] MSG_ID_FINISH_BUILDING_MAP" << std::endl;
            m_slamLauncher.finish();
            break;
        case MSG_ID_SAVE_MAP:
            // std::cout << "[сontroller] MSG_ID_SAVE_MAP" << std::endl;
            m_rosBridge.saveMap();
            break;
        case MSG_ID_CLEAR_MAP:
            // std::cout << "[сontroller] MSG_ID_CLEAR_MAP" << std::endl;
            m_slamLauncher.finish();
            std::cout << "[сontroller] remove map: " << std::filesystem::remove(mahaon::map_dir + "map.data") << std::endl;
            std::filesystem::remove(mahaon::map_dir + "map.posegraph");
            mahaon::async_wait(io_context, [this] {
                m_slamLauncher.start(SlamLauncher::MAPPING, m_pos.x, m_pos.y, m_pos.yaw);
            }, [this]()->bool {
                return !ddddm_slamLauncher.running();
            }, 2000);
            break;
        case MSG_ID_SET_PLANNING: {
            break;
        }
        case MSG_ID_SET_CAMERA_PROPERTY: {
            uint8_t id;
            reader >> id;
            std::cout << "[controller] cam_prop: " << int(id);
            if (id == 1) {
                setCameraProperty(&m_camera, reader);
            } else {
                setCameraProperty(&m_tws, reader);
            }
            break;
        }
        case MSG_ID_SET_IMU_WEIGHT: {
            float weight;
            reader >> weight;
            // m_stateEstimator.setImuWeight(weight);
            break;
        }
        default:
            std::cout << "[controller] неизвестный код функции: " << uint16_t(cmd) << std::endl;
            break;
        }
    });

    // motion controller
    // m_motionController.onDataReceived(std::bind_front(&PacketAssembler::addData, &m_motionControllerPacketAssembler));
    m_motionController.onDataReceived(std::bind_front(&PacketAssembler::addData, &m_motionControllerPacketAssembler));
    m_motionControllerPacketAssembler.onPacketAssembled([this](uint8_t cmd, const std::vector<uint8_t> &data) {
        std::vector<uint8_t> _data(data);
        BufReader reader(_data);
        switch(cmd) {
        case MSG_ID_ENC_CHANGED: {
            float dl, dr;
            reader >> dl >> dr;

            static float x = 0, y = 0, f = 0;
            float b = 0.16;
            float d = (dr + dl) / 2.0;
            float df = (dr - dl) / b;
            float R = d / df;

            if (df != 0) {
                x = x + R * (sin(f + df) - sin(f));
                y = y - R * (cos(f + df) - cos(f));
                f = f + df;
            } else {
                x += d * cos(f);
            }
            // std::vector<uint8_t> msg;
            // BufWriter writer(msg);
            // writer << MSG_ID_ENC_CHANGED << x << y << f;
            // std::cout << x << " " << y << std::endl;
            m_webServer.send(MSG_ID_ENC_CHANGED, x, y, f);
            break;
        }
        case MSG_ID_IMU_CHANGED: {
            break;
        }
        default:
            std::cout << "[сontroller] неизвестный код функции: " << uint16_t(cmd) << std::endl;
            break;
        }
    });

    // lidar_driver
    m_lidarDriver.onNewScanCallback([this](const std::shared_ptr<lidar::Scan> scan) {
        m_laserScanMatcher.newScan(scan);
    });
    m_lidarDriver.onNewResampledScanCallback([this](const sensor_msgs::msg::LaserScan::SharedPtr scan) {
        // m_laserScanMatcher.newScan(scan);
        m_rosBridge.publishScan(scan);
    });

    // scan_matcher
    m_laserScanMatcher.onOdomChanged([this](const nav_msgs::msg::Odometry::SharedPtr odom) {
        // RCLCPP_INFO(ROSbridge::logger(), "pos: %.2f, %.2f, %.2f", x, y, yaw / M_PI * 180.0);
        // m_stateEstimator.setLaserOdom(stamp.seconds(), x, y, yaw, 0, 0, 0);
        // std::cout << "[controller] " << odom->pose.pose.position.x << " " << odom->pose.pose.position.y << std::endl;
        // m_rosBridge.publishLaserOdom(odom);
        m_rosBridge.publishTransform(odom);
    });
    m_laserScanMatcher.onCovarianceEllipseChanged([this](double a, double b, double phi) {
        // RCLCPP_INFO(ROSbridge::logger(), "cov: %.2f, %.2f, %.2f", a, b, phi / M_PI * 180.0);
        m_webServer.send(MSG_ID_LIDAR_COVARIANCE_CHANGED, float(a), float(b), float(phi));
    });

    // навигатор
    m_navigator.onPwmChanged(std::bind_front(&Controller::setMotorPwm, this));
    m_navigator.onWaypointsChanged([this](const std::deque<Navigator::Position> &waypoints) {
        std::vector<uint8_t> buffer;
        BufWriter writer(buffer);
        writer << MSG_ID_WAYPOINTS_UPDATED << uint32_t(waypoints.size());
        for (const auto &waypoint : waypoints) writer << float(waypoint.x) << float(waypoint.y);
        m_webServer.send(buffer);
    });
    m_navigator.onPlanUpdateRequest([this](const Navigator::Position &goal) {
        m_rosBridge.plan(goal.x, goal.y);
    });

    // m_state estimator
    // m_stateEstimator.onPositionChanged(std::bind_front(&ROSbridge::publishTransform, &m_rosBridge));

    // camera
    m_camera.onFrameReceived(std::bind_front(&WebServer::sendCameraFrame, &m_webServer));

    // тепловизор
    m_tws.onFrameReceived(std::bind_front(&WebServer::sendTwsFrame, &m_webServer));

    // gps
    m_gps.onSatellitesChanged([this](uint8_t sattelites) {
        m_webServer.send(MSG_ID_GPS_SATELLITES, sattelites);
    });
    m_gps.onPositionChanged([this](double latitude, double longitude) {
        m_webServer.send(MSG_ID_GLOBAL_POSITION_CHANGED, float(latitude), float(longitude));
    });
}

void Controller::setMotorPwm(int16_t left_motor, int16_t right_motor) {
    std::vector<uint8_t> msg;
    PacketBuilder packetBuilder(msg);
    packetBuilder.begin();
    packetBuilder << MSG_ID_SET_MOTOR_PWM << left_motor << right_motor;
    packetBuilder.end();
    m_motionController.send(msg);
}

void Controller::shutdown() {
    m_rosBridge.shutdown();
    m_webServer.shutdown();
    m_motionController.shutdown();
    m_lidarDriver.shutdown();
    m_slamLauncher.shutdown();
    m_camera.shutdown();
    m_tws.shutdown();
    m_gps.shutdown();
}

template<typename T>
void Controller::setCameraProperty(T *camera, BufReader<std::vector<uint8_t>> &reader) {
    uint8_t property;
    reader >> property;
    std::cout << " " << int(property) << std::endl;
    switch (property) {
    case 1: {
        uint16_t width;
        uint16_t height;
        reader >> width >> height;
        camera->setResolution(width, height);
        break;
    }
    case 2: {
        uint8_t fps;
        reader >> fps;
        camera->setFps(fps);
        break;
    }
    case 3: {
        uint8_t quality;
        reader >> quality;
        camera->setQuality(quality);
        break;
    }
    default:
        break;
    }
}
