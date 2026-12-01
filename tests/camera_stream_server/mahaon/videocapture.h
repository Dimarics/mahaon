#ifndef VIDEOCAPTURE_H
#define VIDEOCAPTURE_H

#include <boost/asio/io_context.hpp>
#include <opencv2/core/mat.hpp>
#include <thread>

class VideoCapture
{
public:
    VideoCapture(boost::asio::io_context &io_context);
    ~VideoCapture();
    void shutdown();
    inline void onFrameReceived(const std::function<void (const std::shared_ptr<cv::Mat>)> &callback) {
        m_frameReceivedCallback = callback;
    }

private:
    float m_fps;
    int m_emptyFrameCount;
    std::thread m_thread;
    std::atomic_bool m_running;
    cv::Mat m_frame;

    std::function<void (const std::shared_ptr<cv::Mat>)> m_frameReceivedCallback;
};

#endif // VIDEOCAPTURE_H
