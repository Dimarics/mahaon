#ifndef CAMERA_USB_H
#define CAMERA_USB_H

#include <boost/asio/io_context.hpp>
#include <opencv2/core/mat.hpp>
#include <thread>

class CameraUSB
{
public:
    CameraUSB(const std::string &device, boost::asio::io_context &io_context);
    ~CameraUSB();
    void shutdown();
    inline void onFrameReceived(const std::function<void (const std::shared_ptr<cv::Mat>)> &callback) {
        m_frameReceivedCallback = callback;
    }

private:
    float m_fps;
    int m_emptyFrameCount;
    std::thread m_thread;
    std::atomic_bool m_running;
    std::function<void (const std::shared_ptr<cv::Mat>)> m_frameReceivedCallback;
};

#endif // CAMERA_USB_H
