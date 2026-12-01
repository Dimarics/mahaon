#include "mahaon/lidar_driver.h"
#include "mahaon/app_config.h"
#include <boost/asio/post.hpp>
#include <rclcpp/time.hpp>
// #include <sl_lidar_driver.h>
#include <memory>
#include <iostream>
// #include "mahaon/rosbridge.h"

LidarDriver::LidarDriver(boost::asio::io_context &io_context)
    : m_running(true)
    , m_newScanCallback([](const std::shared_ptr<lidar::Scan>){})
    , m_newResampledScanCallback([](const sensor_msgs::msg::LaserScan::SharedPtr){})
{
    /*
    m_thread = std::thread([&io_context, this]() {
        YAML::Node config = app_config::params["lidar_driver"];
        if (!config) {
            std::cout << "[lidar_driver] конфигурация лидара не найдена" << std::endl;
            return;
        }

        const std::string port         = config["port"].as<std::string>("");

        const int baudrate             = config["baudrate"].as<int>(115200);
        // const int lidar_type           = config["lidar_type"].as<int>(TYPE_TRIANGLE);
        // const int device_type          = config["device_type"].as<int>(YDLIDAR_TYPE_SERIAL);
        const int sample_rate          = config["sample_rate"].as<int>(3);
        const int abnormal_check_count = config["abnormal_check_count"].as<int>(4);

        const bool resolution_fixed    = config["resolution_fixed"].as<bool>(true);
        const bool reversion           = config["reversion"].as<bool>(false);
        const bool inverted            = config["inverted"].as<bool>(true);
        const bool auto_reconnect      = config["auto_reconnect"].as<bool>(true);
        const bool single_channel      = config["single_channel"].as<bool>(true);
        const bool intensity           = config["intensity"].as<bool>(false);
        const bool support_motor_dtr   = config["support_motor_dtr"].as<bool>(false);
        // const int invalid_range_is_inf = config["invalid_range_is_inf"].as<bool>(false);

        const double angle_max_deg      = config["angle_max"].as<double>(180.f);
        const double angle_min_deg      = config["angle_min"].as<double>(-180.f);
        const double range_max          = config["range_max"].as<double>(8.f);
        const double range_min          = config["range_min"].as<double>(0.12f);
        const double frequency          = config["frequency"].as<double>(10.f);

        const double angle_max          = angle_max_deg / 180.f * M_PI;
        const double angle_min          = angle_min_deg / 180.f * M_PI;

        // создаём канал связи
        sl::Result<sl::IChannel*> channelRes = sl::createSerialPortChannel(port, 1000000);
        if (!channelRes) {
            std::cerr << "[lidar_driver] channel creation failed" << std::endl;
            return;
        }
        sl::IChannel *channel = *channelRes;

        // создаём экземпляр драйвера лидара
        sl::Result<sl::ILidarDriver*> driverRes = sl::createLidarDriver();
        if (!driverRes) {
            std::cerr << "[lidar_driver] driver creation failed" << std::endl;
            delete channel;
            return;
        }
        sl::ILidarDriver *lidar = *driverRes;

        // подключаемся к устройству
        if (SL_IS_FAIL(lidar->connect(channel))) {
            std::cerr << "[lidar_driver] connection error" << std::endl;
            delete lidar;
            delete channel;
            return;
        }

        // проверяем состояние устройства
        sl_lidar_response_device_health_t healthInfo;
        if (SL_IS_FAIL(lidar->getHealth(healthInfo))) {
            std::cerr << "[lidar_driver] health error " << int(healthInfo.error_code) << std::endl;
            if (healthInfo.status == SL_LIDAR_STATUS_ERROR) {
                std::cerr << "[lidar_driver] health error" << std::endl;
            }
            return;
        }

        // запускаем мотор и начинаем сканирование
        lidar->setMotorSpeed(); // стандартная скорость
        std::vector<sl::LidarScanMode> modes;
        lidar->getAllSupportedScanModes(modes);
        sl::LidarScanMode used_mode;
        lidar->startScanExpress(false, modes[1].id, 0, &used_mode);
        std::cout << "[lidar_driver] mode ID: " << used_mode.id << " | name: " << used_mode.scan_mode
                  << " | max distance: " << used_mode.max_distance << "m"
                  << " | us per sample: " << used_mode.us_per_sample << "us"<< std::endl;

        sl_lidar_response_measurement_node_hq_t nodes[8192];
        int mean_size = 0;
        {
            std::vector<int> scan_sizes(50, 0);
            size_t i = 0;
            std::cout << "[lidar_driver] идёт калибровка лидара..." << std::endl;
            while (m_running && i < scan_sizes.size()) {
                size_t count = sizeof(nodes) / sizeof(sl_lidar_response_measurement_node_hq_t);
                sl_result opResult = lidar->grabScanDataHq(nodes, count);
                if (SL_IS_FAIL(opResult)) {
                    std::cout << "[lidar_driver] не удалось получить данные лидара" << std::endl;
                    continue;
                }
                scan_sizes[i] = count;
                ++i;
            }
            mean_size = (scan_sizes.size() % 2 == 0) ?
                        (scan_sizes[scan_sizes.size() / 2] + scan_sizes[scan_sizes.size() / 2 - 1]) / 2 :
                         scan_sizes[scan_sizes.size() / 2];
            std::cout << "[lidar_driver] среднее количество точек в скане: " << mean_size << std::endl;
        }
        const double angle_increment = (angle_max - angle_min) / (mean_size - 1);
        while (m_running) {
            size_t count = sizeof(nodes) / sizeof(sl_lidar_response_measurement_node_hq_t);
            sl_result opResult = lidar->grabScanDataHq(nodes, count);
            if (SL_IS_FAIL(opResult)) continue;

            lidar->ascendScanData(nodes, count); // сортируем точки по возрастанию угла
            std::cout << "[lidar_driver] scan size: " << count << std::endl;

            auto scan = std::make_shared<lidar::Scan>(count);
            scan->range_min = range_min;
            scan->range_max = range_max;
            scan->angle_min = angle_min;
            scan->angle_max = angle_max;
            for (size_t i = 0; i < count; ++i) {
                scan->points[i].range = nodes[i].dist_mm_q2 / 4000.0;
                scan->points[i].angle = nodes[i].angle_z_q14 * M_PI / 2.0 / 16384.0;
                // std::cout << "[lidar_driver] range: " << scan->points[i].range
                //           << " | angle: " << scan->points[i].angle << std::endl;
                // uint8_t quality = nodes[i].quality >> SL_LIDAR_RESP_MEASUREMENT_QUALITY_SHIFT;
            }
            boost::asio::post(io_context, [scan, this] {
                m_newScanCallback(scan);
            });

            auto resampled_scan = std::make_shared<sensor_msgs::msg::LaserScan>();
            resampled_scan->header.stamp = rclcpp::Time(scan->stamp.time_since_epoch().count());
            // std::cout << resampled_scan->header.stamp.nanosec - ROSbridge::timestamp().nanoseconds() << std::endl;
            resampled_scan->header.frame_id = "laser";
            resampled_scan->angle_max = angle_max;
            resampled_scan->angle_min = angle_min;
            resampled_scan->range_max = range_max;
            resampled_scan->range_min = range_min;
            resampled_scan->angle_increment = angle_increment;
            resampled_scan->ranges.resize(mean_size);
            for (int i = 0; i < mean_size; ++i) {
                const double angle = angle_min + i * angle_increment;
                const double min_lim = angle - angle_increment / 2.0;
                const double max_lim = angle + angle_increment / 2.0;
                resampled_scan->ranges[i] = 0;
                for (auto &scan_point : scan->points) {
                    if (min_lim <= scan_point.angle && scan_point.angle < max_lim)
                        resampled_scan->ranges[i] = scan_point.range;
                }
            }
            boost::asio::post(io_context, [resampled_scan = std::move(resampled_scan), this] {
                m_newResampledScanCallback(resampled_scan);
            });
        }
        lidar->stop();
        // drv->setMotorSpeed(0);
        lidar->disconnect();
        delete lidar;
        delete channel;
    });
*/


    m_thread = std::thread([&io_context, this]() {
        YAML::Node config = app_config::params["lidar_driver"];
        if (!config) {
            std::cout << "[lidar_driver] конфигурация лидара не найдена" << std::endl;
            return;
        }
        CYdLidar lidar;

        const std::string port         = config["port"].as<std::string>("");

        const int baudrate             = config["baudrate"].as<int>(115200);
        const int lidar_type           = config["lidar_type"].as<int>(TYPE_TRIANGLE);
        const int device_type          = config["device_type"].as<int>(YDLIDAR_TYPE_SERIAL);
        const int sample_rate          = config["sample_rate"].as<int>(3);
        const int abnormal_check_count = config["abnormal_check_count"].as<int>(4);

        const bool resolution_fixed    = config["resolution_fixed"].as<bool>(true);
        const bool reversion           = config["reversion"].as<bool>(false);
        const bool inverted            = config["inverted"].as<bool>(true);
        const bool auto_reconnect      = config["auto_reconnect"].as<bool>(true);
        const bool single_channel      = config["single_channel"].as<bool>(true);
        const bool intensity           = config["intensity"].as<bool>(false);
        const bool support_motor_dtr   = config["support_motor_dtr"].as<bool>(false);
        // const int invalid_range_is_inf = config["invalid_range_is_inf"].as<bool>(false);

        const float angle_max_deg      = config["angle_max"].as<float>(180.f);
        const float angle_min_deg      = config["angle_min"].as<float>(-180.f);
        const float range_max          = config["range_max"].as<float>(8.f);
        const float range_min          = config["range_min"].as<float>(0.12f);
        const float frequency          = config["frequency"].as<float>(10.f);

        const float angle_max          = angle_max_deg / 180.f * M_PI;
        const float angle_min          = angle_min_deg / 180.f * M_PI;

        lidar.setlidaropt(LidarPropSerialPort, port.c_str(), port.size());

        lidar.setlidaropt(LidarPropSerialBaudrate,      &baudrate, sizeof(int));
        lidar.setlidaropt(LidarPropLidarType,           &lidar_type, sizeof(int));
        lidar.setlidaropt(LidarPropDeviceType,          &device_type, sizeof(int));
        lidar.setlidaropt(LidarPropSampleRate,          &sample_rate, sizeof(int));
        lidar.setlidaropt(LidarPropAbnormalCheckCount,  &abnormal_check_count, sizeof(int));

        lidar.setlidaropt(LidarPropFixedResolution,     &resolution_fixed, sizeof(bool));
        lidar.setlidaropt(LidarPropReversion,           &reversion, sizeof(bool));
        lidar.setlidaropt(LidarPropInverted,            &inverted, sizeof(bool));
        lidar.setlidaropt(LidarPropAutoReconnect,       &auto_reconnect, sizeof(bool));
        lidar.setlidaropt(LidarPropSingleChannel,       &single_channel, sizeof(bool));
        lidar.setlidaropt(LidarPropIntenstiy,           &intensity, sizeof(bool));
        lidar.setlidaropt(LidarPropSupportMotorDtrCtrl, &support_motor_dtr, sizeof(bool));

        lidar.setlidaropt(LidarPropMinAngle,            &angle_min_deg, sizeof(float));
        lidar.setlidaropt(LidarPropMaxAngle,            &angle_max_deg, sizeof(float));
        lidar.setlidaropt(LidarPropMinRange,            &range_min, sizeof(float));
        lidar.setlidaropt(LidarPropMaxRange,            &range_max, sizeof(float));
        lidar.setlidaropt(LidarPropScanFrequency,       &frequency, sizeof(float));

        bool ret = false;
        while (m_running && !ret) {
            ret = lidar.initialize();
            if (ret) {
                lidar.turnOn();
            } else {
                std::cout << "[lidar_driver] ошибка инициализации: " << lidar.DescribeError() << std::endl;
                std::cout << "[lidar_driver] reconnect..." << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        }

        int mean_size = 0;
        {
            // вычисление среднего медианного количества точек в скане
            std::vector<int> scan_sizes(50, 0);
            size_t i = 0;
            std::cout << "[lidar_driver] идёт калибровка лидара..." << std::endl;
            while (m_running && ydlidar::os_isOk() && i < scan_sizes.size()) {
                LaserScan scan;
                if (!lidar.doProcessSimple(scan)) {
                    std::cout << "[lidar_driver] не удалось получить данные лидара" << std::endl;
                    continue;
                }
                scan_sizes[i] = scan.size;
                ++i;
            }
            mean_size = (scan_sizes.size() % 2 == 0) ?
                        (scan_sizes[scan_sizes.size() / 2] + scan_sizes[scan_sizes.size() / 2 - 1]) / 2 :
                         scan_sizes[scan_sizes.size() / 2];
        }
        std::cout << "[lidar_driver] среднее количество точек в скане: " << mean_size << std::endl;

        const float angle_increment = (angle_max - angle_min) / (mean_size - 1);
        while (m_running && ydlidar::os_isOk()) {
            auto yd_scan = std::make_shared<LaserScan>();
            if (!lidar.doProcessSimple(*yd_scan)) {
                std::cout << "[lidar_driver] не удалось получить данные лидара" << std::endl;
                continue;
            }
            std::sort(yd_scan->points.begin(), yd_scan->points.end(), [](const LaserPoint &a, const LaserPoint &b) {
                return a.angle < b.angle;
            });

            auto scan = std::make_shared<lidar::Scan>(yd_scan->size);
            scan->range_min = range_min;
            scan->range_max = range_max;
            scan->angle_min = angle_min;
            scan->angle_max = angle_max;
            for (size_t i = 0; i < yd_scan->size; ++i) {
                scan->points[i].range = yd_scan->points[i].range;
                scan->points[i].angle = yd_scan->points[i].angle;
            }
            boost::asio::post(io_context, [scan, this] {
                m_newScanCallback(scan);
            });

            auto resampled_scan = std::make_shared<sensor_msgs::msg::LaserScan>();
            resampled_scan->header.stamp = rclcpp::Time(yd_scan->stamp);
            resampled_scan->header.frame_id = "laser";
            resampled_scan->angle_max = angle_max;
            resampled_scan->angle_min = angle_min;
            resampled_scan->range_max = range_max;
            resampled_scan->range_min = range_min;
            resampled_scan->angle_increment = angle_increment;
            resampled_scan->ranges.resize(mean_size);
            for (int i = 0; i < mean_size; ++i) {
                const float angle = angle_min + i * angle_increment;
                const float min_lim = angle - angle_increment / 2.f;
                const float max_lim = angle + angle_increment / 2.f;
                resampled_scan->ranges[i] = 0;
                for (auto &scan_point : yd_scan->points) {
                    if (min_lim <= scan_point.angle && scan_point.angle < max_lim)
                        resampled_scan->ranges[i] = scan_point.range;
                }
            }
            boost::asio::post(io_context, [resampled_scan = std::move(resampled_scan), this] {
                // static std::chrono::steady_clock::time_point t = std::chrono::steady_clock::now();
                m_newResampledScanCallback(resampled_scan);
                // std::cout << "[lidar_driver] " << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t) << std::endl;
                // t = std::chrono::steady_clock::now();
            });
            // std::cout << "[lidar_driver] " << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()) << std::endl;
            // std::cout << "[lidar_driver] " << ROSbridge::timestamp().nanoseconds() / 1e6 << std::endl;
        }
        lidar.turnOff();
        lidar.disconnecting();
    });

}

LidarDriver::~LidarDriver() {
    m_thread.join();
}

void LidarDriver::shutdown() {
    m_running = false;
}
