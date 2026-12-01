#include "mahaon/camera_csi.h"
#include <libcamera/formats.h>
#include <libcamera/property_ids.h>
#include <sys/mman.h>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

CameraCSI::CameraCSI(const std::string &model)
    : m_frameReceivedCallback([](const std::shared_ptr<cv::Mat>){})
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

    // настройка конфигурации
    std::unique_ptr<libcamera::CameraConfiguration> config =
            m_camera->generateConfiguration({ libcamera::StreamRole::Viewfinder });
    if (!config || config->size() == 0) {
        std::cerr << "[camera_csi] ошибка генерации конфигурации" << std::endl;
        return;
    }

    libcamera::StreamConfiguration &streamConfig = config->at(0);
    streamConfig.size.width = 1920;
    streamConfig.size.height = 1080;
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
    m_camera->requestCompleted.connect(this, [this](libcamera::Request *req) {
        if (req->status() == libcamera::Request::RequestCancelled) {
            std::cerr << "[camera_csi] запрос отменен" << std::endl;
        } else {
            const libcamera::FrameBuffer *buffer = req->buffers().begin()->second;
            const libcamera::StreamConfiguration config = req->buffers().begin()->first->configuration();
            const libcamera::FrameBuffer::Plane &plane = buffer->planes()[0];

            // 1. Вручную выполнить mmap памяти DMA-BUF
            void *mappedData = mmap(nullptr, plane.length, PROT_READ, MAP_SHARED, plane.fd.get(), 0);
            if (mappedData == MAP_FAILED) {
                std::cerr << "[camera_csi] mmap failed" << std::endl;
                return;
            }

            cv::Mat mat(config.size.height, config.size.width, CV_8UC3, mappedData, config.stride);
            m_frameReceivedCallback(std::make_shared<cv::Mat>(mat.clone()));

            munmap(mappedData, plane.length);
        }
        req->reuse(libcamera::Request::ReuseBuffers);
        m_camera->queueRequest(req);
    });

    // запуск камеры и отправка запроса
    m_camera->start();
    m_camera->queueRequest(m_request.get());
}

CameraCSI::~CameraCSI() {
}

void CameraCSI::shutdown() {
    if (m_camera) m_camera->stop();
    // m_allocator->free(m_stream);
    if (m_camera) m_camera->release();
}
