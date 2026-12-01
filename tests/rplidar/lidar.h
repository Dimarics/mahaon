#ifndef LIDAR_H
#define LIDAR_H

#include <atomic>
#include <functional>
#include <thread>
#include <vector>

class Lidar
{
public:
    struct ScanPoint {
        ScanPoint() : range(0), angle(0) {}
        double range;
        double angle;
    };
    Lidar();
    ~Lidar();
    void shutdown();
    inline void onScanReceived(const std::function<void (const std::vector<ScanPoint>&)> &callback) {
        m_scanReceivedCallback = callback;
    }

private:
    std::atomic_bool m_running;
    std::thread m_thread;
    std::function<void (const std::vector<ScanPoint>&)> m_scanReceivedCallback;
};

#endif // LIDAR_H
