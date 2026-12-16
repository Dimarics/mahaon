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
    void setFps(float fps);
    void setResolution(uint width, uint height);
    void setQuality(uint8_t quality);
    void shutdown();
    inline void onFrameReceived(const std::function<void (const std::vector<uint8_t>&)> &callback) {
        m_frameReceivedCallback = callback;
    }

private:
    std::atomic_bool m_running;
    std::atomic_uint16_t m_width;
    std::atomic_uint16_t m_height;
    std::atomic<float> m_fps;
    std::atomic_uint8_t m_quality;
    int m_emptyFrameCount;
    std::thread m_thread;
    std::function<void (const std::vector<uint8_t>&)> m_frameReceivedCallback;
};

#endif // CAMERA_USB_H
