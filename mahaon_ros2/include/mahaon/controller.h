#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "mahaon/buf_datastream.h"
#include "mahaon/camera_csi.h"
#include "mahaon/camera_usb.h"
#include "mahaon/gps.h"
#include "mahaon/laser_scan_matcher.h"
#include "mahaon/lidar_driver.h"
#include "mahaon/navigator.h"
#include "mahaon/packetassembler.h"
#include "mahaon/rosbridge.h"
#include "mahaon/serialport.h"
#include "mahaon/slam_launcher.h"
// #include "mahaon/stateestimator.h"
#include "mahaon/webserver.h"
#include <boost/process/v2/process.hpp>

class Controller
{
public:
    enum MSG_ID : uint8_t {
        MSG_ID_COMMAND_ACCEPTED = 1,

        MSG_ID_YAW_CHANGED,
        MSG_ID_LOCAL_POSITION_CHANGED,
        MSG_ID_GLOBAL_POSITION_CHANGED,
        MSG_ID_SCAN_RECEIVED,
        MSG_ID_VELOCITIES_CHANGED,

        MSG_ID_SET_MOVE_PARAMS,
        MSG_ID_SET_MOTOR_PWM,
        MSG_ID_SET_MOTOR_SPEEDS,
        MSG_ID_SET_SPEEDS,
        MSG_ID_SET_WAYPOINT,
        MSG_ID_ADD_WAYPOINT,
        MSG_ID_SET_WAYPOINTS,
        MSG_ID_CLEAR_WAYPOINTS,
        MSG_ID_WAYPOINTS_UPDATED,

        MSG_ID_AUTOPILOT_ENABLE,
        MSG_ID_AUTOPILOT_DISABLE,
        MSG_ID_START_BUILDING_MAP,
        MSG_ID_FINISH_BUILDING_MAP,
        MSG_ID_SAVE_MAP,
        MSG_ID_CLEAR_MAP,
        MSG_ID_MAP_UPDATED,
        MSG_ID_MOWING_ENABLE,
        MSG_ID_MOWING_DISABLE,
        MSG_ID_SET_PLANNING,
        MSG_ID_SET_CAMERA_PROPERTY,

        // debug
        MSG_ID_ENC_CHANGED,
        MSG_ID_IMU_CHANGED,
        MSG_ID_LIDAR_COVARIANCE_CHANGED,
        MSG_ID_GPS_SATELLITES,
        MSG_ID_SET_IMU_WEIGHT
    };
    struct Position {
        double x = 0;
        double y = 0;
        double yaw = 0;
    };
    Controller(boost::asio::io_context &io_context);
    void setMotorPwm(int16_t left_motor, int16_t right_motor);
    void shutdown();

private:
    Position m_pos;
    ROSbridge m_rosBridge;
    WebServer m_webServer;
    SerialPort m_motionController;
    PacketAssembler m_motionControllerPacketAssembler;
    LidarDriver m_lidarDriver;
    LaserScanMatcher m_laserScanMatcher;
    SlamLauncher m_slamLauncher;
    Navigator m_navigator;
    // StateEstimator m_stateEstimator;
    CameraCSI m_camera;
    CameraUSB m_tws;
    GPS m_gps;

    template <typename T>
    void setCameraProperty(T *camera, BufReader<std::vector<uint8_t>> &reader);
};

#endif // CONTROLLER_H
