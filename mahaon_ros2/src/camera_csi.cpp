#include "mahaon/camera_csi.h"
#include <libcamera/formats.h>
#include <libcamera/control_ids.h>
#include <libcamera/property_ids.h>
#include <sys/mman.h>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

CameraCSI::CameraCSI(const std::string &model)
    : m_camera(nullptr)
    , m_width(720)
    , m_height(480)
    , m_fps(15)
    , m_quality(80)
    , m_allocator(nullptr)
    , m_stream(nullptr)
    , m_request(nullptr)
    , m_frameReceivedCallback([](const std::vector<uint8_t>&){})
{
    m_cameraManager.start();

    // получение списка камер
    std::vector<std::shared_ptr<libcamera::Camera>> cameras = m_cameraManager.cameras();
    if (cameras.empty()) {
        std::cerr << "[camera_csi] cameras not found" << std::endl;
        return;
    } else {
        std::cout << "[camera_csi] найдено камер: " << cameras.size() << std::endl;
    }
    for (auto &camera : cameras) {
        std::string prop_model(*camera->properties().get(libcamera::properties::Model));
        std::cout << "[camera_csi] model: " << prop_model << std::endl;
        if (prop_model == model) {
            m_camera = camera;
            // break;
        }
    }
    if (m_camera.get() == nullptr) {
        std::cerr << "[camera_csi] указанная камера не найдена" << std::endl;
        return;
    }
    std::cout << "[camera_csi] используется камера: " << m_camera->id() << std::endl;

    if (m_camera->acquire()) {
        std::cerr << "[camera_csi] не удалось получить доступ к камере" << std::endl;
        return;
    }

    startCamera();
}

CameraCSI::~CameraCSI() {
    delete m_allocator;
    delete m_stream;
}

void CameraCSI::setFps(float fps) {
    if (m_fps == fps) return;
    stopCamera();
    m_fps = fps;
    startCamera();
}

void CameraCSI::setResolution(uint width, uint height) {
    if (m_width == width && m_height == height) return;
    stopCamera();
    m_width = width;
    m_height = height;
    startCamera();
}

void CameraCSI::setQuality(uint8_t quality) {
    m_quality = quality;
}

void CameraCSI::startCamera() {

    // настройка конфигурации
    std::unique_ptr<libcamera::CameraConfiguration> config =
            m_camera->generateConfiguration({ libcamera::StreamRole::Viewfinder });
    if (!config || config->size() == 0) {
        std::cerr << "[camera_csi] ошибка генерации конфигурации" << std::endl;
        return;
    }

    libcamera::StreamConfiguration &streamConfig = config->at(0);
    streamConfig.size.width = m_width;
    streamConfig.size.height = m_height;
    streamConfig.pixelFormat = libcamera::formats::RGB888;
    if (config->validate() == libcamera::CameraConfiguration::Invalid) {
        std::cerr << "[camera_csi] неверная конфигурация" << std::endl;
        return;
    }
    if (m_camera->configure(config.get())) {
        std::cerr << "[camera_csi] не удалось применить конфигурацию" << std::endl;
        return;
    }

    // выделение буферов памяти
    m_allocator = new libcamera::FrameBufferAllocator(m_camera);
    m_stream = streamConfig.stream();
    if (m_allocator->allocate(m_stream) < 0) {
        std::cerr << "[camera_csi] ошибка выделения буферов" << std::endl;
        return;
    }

    // запрос на захват
    m_request = m_camera->createRequest();
    if (!m_request) {
        std::cerr << "[camera_csi] ошибка создания запроса" << std::endl;
        return;
    }

    const std::vector<std::unique_ptr<libcamera::FrameBuffer>> &buffers = m_allocator->buffers(m_stream);
    if (m_request->addBuffer(m_stream, buffers[0].get()) < 0) {
        std::cerr << "[camera_csi] ошибка добавления буфера в запрос" << std::endl;
        return;
    }

    // обработчик завершения запроса
    m_camera->requestCompleted.connect(this, [this](libcamera::Request *request) {
        if (request->status() == libcamera::Request::RequestCancelled) {
            std::cerr << "[camera_csi] запрос отменен" << std::endl;
        } else {
            // static auto time = std::chrono::steady_clock::now();
            // auto current_time = std::chrono::steady_clock::now();
            // std::cout << "[camera_csi] stamp: " << std::chrono::duration_cast<std::chrono::milliseconds>(current_time - time) << std::endl;
            // time = current_time;

            const libcamera::FrameBuffer *buffer = request->buffers().begin()->second;
            const libcamera::StreamConfiguration config = request->buffers().begin()->first->configuration();
            const libcamera::FrameBuffer::Plane &plane = buffer->planes()[0];

            void *mappedData = mmap(nullptr, plane.length, PROT_READ, MAP_SHARED, plane.fd.get(), 0);
            if (mappedData == MAP_FAILED) {
                std::cerr << "[camera_csi] mmap failed" << std::endl;
                return;
            }

            cv::Mat frame(config.size.height, config.size.width, CV_8UC3, mappedData, config.stride);
            // std::cout << "[camera_usb] resolution: " << frame.rows << " " << frame.cols << std::endl;
            std::vector<uint8_t> frame_buffer;
            cv::imencode(".jpg", frame, frame_buffer, {cv::IMWRITE_JPEG_QUALITY, m_quality});
            m_frameReceivedCallback(frame_buffer);

            munmap(mappedData, plane.length);
        }
        request->reuse(libcamera::Request::ReuseBuffers);
        m_camera->queueRequest(request);
    });
    // std::cout << "[camera_csi] fps: " << m_fps << std::endl;
    int64_t new_frame_time = 1e6 / m_fps;
    libcamera::ControlList controls(m_camera->controls());
    controls.set(libcamera::controls::FrameDurationLimits, { new_frame_time, new_frame_time });
    m_camera->start(&controls);
    m_camera->queueRequest(m_request.get());
}

void CameraCSI::stopCamera() {
    if (m_camera.get()) {
        m_camera->stop();
        m_camera->requestCompleted.disconnect();
    }
    m_request.reset();
    if (m_allocator && m_stream) {
        m_allocator->free(m_stream);
    }
}

void CameraCSI::shutdown() {
    if (m_camera.get()) {
        m_camera->release();
        m_camera.reset();
    }
    m_cameraManager.stop();
}
