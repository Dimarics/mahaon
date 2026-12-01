#include "mahaon/camera_usb.h"
#include <boost/asio/post.hpp>
#include <iostream>
#include <opencv2/videoio.hpp>

CameraUSB::CameraUSB(const std::string &device, boost::asio::io_context &io_context)
    : m_fps(30)
    , m_emptyFrameCount(0)
    , m_running(true)
    , m_frameReceivedCallback([](const std::shared_ptr<cv::Mat>){})
{
    m_thread = std::thread([device, &io_context, this] {
        cv::VideoCapture videoCapture(device);
        while (m_running) {
            if (!videoCapture.isOpened()) {
                // videoCapture.set(cv::CAP_PROP_FRAME_WIDTH, 640);   // Ширина кадра
                // videoCapture.set(cv::CAP_PROP_FRAME_HEIGHT, 480);  // Высота кадра
                // videoCapture.set(cv::CAP_PROP_FPS, 30);            // Кадров в секунду
                // videoCapture.set(cv::CAP_PROP_BUFFERSIZE, 1);      // Размер буффера
                std::cout << "[video_capture] подключение не установлено. Повторная попытка..." << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            if (videoCapture.grab()) {
                auto frame = std::make_shared<cv::Mat>();
                videoCapture.retrieve(*frame);
                // std::cout << "[video_capture] rows: " << frame->rows << ", cols: " << frame->cols << std::endl;
                boost::asio::post(io_context, [frame = std::move(frame), this] {
                    m_frameReceivedCallback(frame);
                });
            }
        }
        videoCapture.release();
    });
}

CameraUSB::~CameraUSB() {
    m_thread.join();
}

void CameraUSB::shutdown() {
    m_running = false;
}
