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
    void shutdown();
    inline void onFrameReceived(const std::function<void (const std::shared_ptr<cv::Mat>)> &callback) {
        m_frameReceivedCallback = callback;
    }

private:
    libcamera::CameraManager m_cameraManager;
    std::shared_ptr<libcamera::Camera> m_camera;
    libcamera::FrameBufferAllocator *m_allocator;
    libcamera::Stream *m_stream;
    std::unique_ptr<libcamera::Request> m_request;
    std::function<void (const std::shared_ptr<cv::Mat>)> m_frameReceivedCallback;
};

#endif // CAMERA_CSI_H
