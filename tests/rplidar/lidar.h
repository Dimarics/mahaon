#ifndef LIDAR_H
#define LIDAR_H

#include "qpoint.h"
#include <atomic>
#include <functional>
#include <thread>
#include <vector>

class Lidar
{
public:
    Lidar();
    ~Lidar();
    void shutdown();
    inline void onScanReceived(const std::function<void (std::vector<QPointF>)> &callback) {
        m_scanReceivedCallback = callback;
    }

private:
    std::atomic_bool m_running;
    std::thread m_thread;
    std::function<void (const std::vector<QPointF>&)> m_scanReceivedCallback;
};

#endif // LIDAR_H
