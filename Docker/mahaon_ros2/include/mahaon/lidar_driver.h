#ifndef LIDARDRIVER_H
#define LIDARDRIVER_H

#include <atomic>
#include <boost/asio/io_context.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <src/CYdLidar.h>
#include <thread>

#if defined(_MSC_VER)
#pragma comment(lib, "ydlidar_sdk.lib")
#endif
namespace lidar {

struct ScanPoint {
    ScanPoint() : range(0), angle(0) {}
    double range;
    double angle;
};

struct Scan {
    Scan(size_t size) : points(size) { }
    double range_min;
    double range_max;
    double angle_min;
    double angle_max;
    std::chrono::system_clock::time_point stamp;
    std::vector<ScanPoint> points;
};

}

class LidarDriver
{
public:
    LidarDriver(boost::asio::io_context &io_context);
    ~LidarDriver();
    void shutdown();
    inline void onNewScanCallback(const std::function<void (const std::shared_ptr<lidar::Scan>)> &callback) {
        m_newScanCallback = callback;
    }
    inline void onNewResampledScanCallback(const std::function<void (const sensor_msgs::msg::LaserScan::SharedPtr)> &callback) {
        m_newResampledScanCallback = callback;
    }

private:
    std::thread m_thread;
    std::atomic_bool m_running;
    std::function<void (const std::shared_ptr<lidar::Scan>)> m_newScanCallback;
    std::function<void (const sensor_msgs::msg::LaserScan::SharedPtr)> m_newResampledScanCallback;
};

#endif // LIDARDRIVER_H
