#ifndef LASER_SCAN_MATCHER_H
#define LASER_SCAN_MATCHER_H

#include <csm/csm.h>
#include <mahaon/rosbridge.h>
#include "mahaon/lidar_driver.h"

class LaserScanMatcher
{
public:
    LaserScanMatcher();

    void newScan(const std::shared_ptr<lidar::Scan> &scan);
    void newScan(const sensor_msgs::msg::LaserScan::SharedPtr &scan_msg);

    inline void onOdomChanged(const std::function<void (const nav_msgs::msg::Odometry::SharedPtr odom)> &callback) {
        m_odomChangedCallback = callback;
    }
    inline void onCovarianceEllipseChanged(const std::function<void (double, double, double)> &callback) {
        m_covarianceEllipseChangedCallback = callback;
    }

private:
    bool m_initialized;
    LDP m_prev_ldp;
    sm_params m_sm_params;
    double m_globalX;
    double m_globalY;
    double m_globalYaw;
    rclcpp::Time m_stamp;

    void processScan(LDP& curr_ldp_scan, const rclcpp::Time &stamp);
    void laserScanToLDP(const std::shared_ptr<lidar::Scan> &scan, LDP& ldp);
    void laserScanMsgToLDP(const sensor_msgs::msg::LaserScan::SharedPtr &scan_msg, LDP& ldp);

    std::function<void (const nav_msgs::msg::Odometry::SharedPtr odom)> m_odomChangedCallback;
    std::function<void (double, double, double)> m_covarianceEllipseChangedCallback;
};

#endif // LASER_SCAN_MATCHER_H
