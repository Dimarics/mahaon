#include "mahaon/camera_usb.h"
#include <boost/asio/post.hpp>
#include <iostream>
#include <opencv2/videoio.hpp>
#include <opencv2/imgcodecs.hpp>

CameraUSB::CameraUSB(const std::string &device, boost::asio::io_context &io_context)
    : m_running(true)
    , m_width(0)
    , m_height(0)
    , m_fps(15)
    , m_quality(100)
    , m_emptyFrameCount(0)
    , m_frameReceivedCallback([](const std::vector<uint8_t>&){})
{
    m_thread = std::thread([device, &io_context, this] {
        cv::VideoCapture videoCapture(device);
        while (m_running) {
            if (!videoCapture.isOpened()) {
                // videoCapture.set(cv::CAP_PROP_FRAME_WIDTH, 640);   // Ширина кадра
                // videoCapture.set(cv::CAP_PROP_FRAME_HEIGHT, 480);  // Высота кадра
                videoCapture.set(cv::CAP_PROP_FPS, m_fps);            // Кадров в секунду
                // videoCapture.set(cv::CAP_PROP_BUFFERSIZE, 1);      // Размер буффера
                // std::cout << "[camera_usb] подключение не установлено. Повторная попытка..." << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            if (videoCapture.grab()) {
                static auto time = std::chrono::steady_clock::now();
                auto current_time = std::chrono::steady_clock::now();
                if ((current_time - time).count() >= 1e9 / m_fps) {
                    // std::cout << "[camera_usb] stamp: " << std::chrono::duration_cast<std::chrono::milliseconds>(current_time - time) << std::endl;
                    time = current_time;
                    cv::Mat frame;
                    videoCapture.retrieve(frame);
                    // std::cout << "[camera_usb] resolution: " << frame.rows << " " << frame.cols << std::endl;
                    std::vector<uint8_t> frame_buffer;
                    cv::imencode(".jpg", frame, frame_buffer, {cv::IMWRITE_JPEG_QUALITY, m_quality});
                    boost::asio::post(io_context, [frame_buffer = std::move(frame_buffer), this] {
                        m_frameReceivedCallback(frame_buffer);
                    });
                }
            }
        }
        videoCapture.release();
    });
}

CameraUSB::~CameraUSB() {
    m_thread.join();
}

void CameraUSB::setFps(float fps) {
    m_fps = fps;
}

void CameraUSB::setResolution(uint width, uint height) {
    m_width = width;
    m_height = height;
}

void CameraUSB::setQuality(uint8_t quality) {
    m_quality = quality;
}

void CameraUSB::shutdown() {
    m_running = false;
}
