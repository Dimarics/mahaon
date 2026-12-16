#ifndef CAMERA_CSI_H
#define CAMERA_CSI_H

// #if defined(__arm__) || defined(__aarch64__)

#include <boost/asio/io_context.hpp>
#include <libcamera/camera_manager.h>
#include <libcamera/camera.h>
#include <libcamera/framebuffer_allocator.h>
#include <opencv2/core/mat.hpp>

class CameraCSI
{
public:
    CameraCSI(const std::string &model);
    ~CameraCSI();
    void setFps(float fps);
    void setResolution(uint width, uint height);
    void setQuality(uint8_t quality);
    void startCamera();
    void stopCamera();
    void shutdown();
    inline void onFrameReceived(const std::function<void (const std::vector<uint8_t>&)> &callback) {
        m_frameReceivedCallback = callback;
    }

private:
    uint16_t m_width;
    uint16_t m_height;
    float m_fps;
    uint8_t m_quality;
    libcamera::CameraManager m_cameraManager;
    std::shared_ptr<libcamera::Camera> m_camera;
    libcamera::FrameBufferAllocator *m_allocator;
    libcamera::Stream *m_stream;
    std::unique_ptr<libcamera::Request> m_request;
    std::function<void (const std::vector<uint8_t>&)> m_frameReceivedCallback;
};

#endif // CAMERA_CSI_H
