#include "lidar.h"
#include "qdebug.h"
#include "sl_lidar_driver.h"
#include <iostream>

Lidar::Lidar() : m_running(true) {
    m_thread = std::thread([this] {
        // создаём канал связи
        sl::Result<sl::IChannel*> channelRes = sl::createSerialPortChannel("COM9", 1000000);
        if (!channelRes) {
            std::cerr << "[lidar_driver] channel creation failed" << std::endl;
            return;
        }
        sl::IChannel *channel = *channelRes;

        // создаём экземпляр драйвера лидара
        sl::Result<sl::ILidarDriver*> driverRes = sl::createLidarDriver();
        if (!driverRes) {
            std::cerr << "[lidar_driver] driver creation failed" << std::endl;
            delete channel;
            return;
        }
        sl::ILidarDriver *drv = *driverRes;

        // подключаемся к устройству
        if (SL_IS_FAIL(drv->connect(channel))) {
            std::cerr << "[lidar_driver] connection error" << std::endl;
            delete drv;
            delete channel;
            return;
        }

        // проверяем состояние устройства
        sl_lidar_response_device_health_t healthInfo;
        if (SL_IS_FAIL(drv->getHealth(healthInfo))) {
            std::cerr << "[lidar_driver] health error " << int(healthInfo.error_code) << std::endl;
            if (healthInfo.status == SL_LIDAR_STATUS_ERROR) {
                std::cerr << "[lidar_driver] health error" << std::endl;
            }
            return;
        }

        // запускаем мотор и начинаем сканирование
        drv->setMotorSpeed(); // стандартная скорость
        std::vector<sl::LidarScanMode> modes;
        drv->getAllSupportedScanModes(modes);
        sl::LidarScanMode used_mode;
        drv->startScanExpress(false, modes[0].id, 0, &used_mode);
        std::cout << "[lidar_driver] mode ID: " << used_mode.id << " | name: " << used_mode.scan_mode
                  << " | max distance: " << used_mode.max_distance << "m"
                  << " | us per sample: " << used_mode.us_per_sample << "us"<< std::endl;

        sl_lidar_response_measurement_node_hq_t nodes[8192];
        while (m_running) {
            size_t count = sizeof(nodes) / sizeof(sl_lidar_response_measurement_node_hq_t);
            // Ждём и забираем данные за один полный оборот
            sl_result opResult = drv->grabScanDataHq(nodes, count);
            if (SL_IS_OK(opResult)) {
                drv->ascendScanData(nodes, count); // сортируем точки по возрастанию угла
                std::cout << "[lidar_driver] scan size: " << count << std::endl;
                std::vector<QPointF> points(count);
                for (size_t i = 0; i < count; ++i) {
                    // Перевод сырых значений в градусы и миллиметры
                    uint8_t quality = nodes[i].quality >> SL_LIDAR_RESP_MEASUREMENT_QUALITY_SHIFT;
                    // qDebug() << quality;
                    if (quality < 5) continue;
                    qreal angle = nodes[i].angle_z_q14 * M_PI / 2.0 / 16384.0;
                    qreal distance = nodes[i].dist_mm_q2 / 4.0 / 1000.0;

                    points[i] = QPointF(distance * cos(angle), distance * sin(angle));
                }
                m_scanReceivedCallback(std::move(points));
            }
        }

        // корректная остановка и освобождение памяти
        drv->stop();
        // drv->setMotorSpeed(0);
        drv->disconnect();
        delete drv;
        delete channel;
    });
}

void Lidar::shutdown() {
    m_running = false;
    std::cout << "[lidar_driver] lidar shutdown" << std::endl;
}

Lidar::~Lidar() {
    m_thread.join();
}
