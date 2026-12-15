#include "lidarmap.h"
#include "appglobal.h"
#include "websocketinterface.h"
#include <QPainter>
#include <QTimer>
#include <QQuickWindow>

LidarMap::LidarMap(QQuickItem *parent)
    : QQuickPaintedItem(parent)
    , m_keepDevicePixelRatio(true)
    , m_scanVisible(false)
    , m_trajectoryVisible(false)
    , m_relative(false)
    , m_zoom(1.0)
    , m_yaw(0.0)
    , m_currentPos(QPointF(0, 0))
    , m_targetPos(QPointF(NAN, NAN))
    , m_map {
          .width = 200,
          .height = 200,
          .origin_x = -10.0f,
          .origin_y = -10.0f,
          .resolution = 0.1f,
          .cell_pixel_size = 0.0,
          .data = {}
        }
    , m_webSocket(new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this))
    , m_covEllipse{0, 0, 0}
{
    setFillColor(QColor(114, 138, 133));
    // setFillColor(QColor(90, 110, 100));
    // setFillColor(QColor(127, 127, 127));

    // setMipmap(true);
    // connect(window(), &QQuickWindow::visibilityChanged, this, &QQuickItem::update);

    // m_webSocket->open(QUrl("ws://192.168.0.0:8081/lidarMapViewer"));
    // m_webSocket->open(QUrl("ws://192.168.1.65:8081/lidarMapViewer"));
    // m_webSocket->open(QUrl("ws://192.168.31.21:8081/lidarMapViewer"));
    connect(m_webSocket, &QWebSocket::binaryMessageReceived, this, [this](const QByteArray &data) {
        QDataStream stream(data);
        stream >> m_map.width >> m_map.height >> m_map.origin_x >> m_map.origin_y >> m_map.resolution;
        // m_map.data = QList<uint8_t>(m_map.size_x * m_map.size_y);
        for (uint32_t i = 0; i < m_map.data.size(); ++i) {
            uint8_t cell;
            stream >> cell;
            m_map.data[i] = cell;
        }
        // qDebug() << m_map.min_x << m_map.min_y << m_map.resolution << m_map.size_x << m_map.size_y;
        update();
    });
    QTimer *connectTimer = new QTimer(this);
    connectTimer->setInterval(1000);
    connect(connectTimer, &QTimer::timeout, this, [this] {
        if (m_webSocket->state() == QAbstractSocket::UnconnectedState) {
            m_webSocket->open(m_webSocket->requestUrl());
        }
    });
    connectTimer->start();

    //-------------------------------------------------------
    auto interface = qobject_cast<WebSocketInterface*>(AppGlobal::instance()->interface());
    connect(interface, &WebSocketInterface::connectedChanged, this, [interface, this]() {
        if (interface->connected()) {
            // m_zoom = 1.0;
            m_yaw = 0.0;
            m_currentPos = QPointF(0, 0);
            m_targetPos = QPointF(NAN, NAN);
            m_map.width = 200;
            m_map.height = 200;
            m_map.origin_x = -10.0f;
            m_map.origin_y = -10.0f;
            m_map.resolution = 0.1f;
            m_map.cell_pixel_size = 0.0;
            m_map.data.clear();
            update();
        }
    });
    // connect(interface, &WebSocketInterface::mapCellPositionChanged, this, [this](const QPoint cellPos) {
    //     m_currentCellPos = cellPos;
    //     m_trajectory << cellPos;
    //     update();
    // });
    connect(interface, &WebSocketInterface::localPositionChanged, this, [this](float x, float y, float yaw) {
        // qDebug() << yaw / M_PI * 180.0;
        m_yaw = yaw / M_PI * 180.0;
        m_currentPos = QPointF(x, y);
        QPointF delta(m_currentPos - m_trajectory.back());
        if (!m_trajectory.isEmpty() &&
                delta.x() * delta.x() + delta.y() * delta.y() >= m_map.resolution * m_map.resolution) {
            m_trajectory << m_currentPos;
        }
        update();
    });
    connect(interface, &WebSocketInterface::encPositionChanged, this, [this](float x, float y, float) {
        // qDebug() << QString("x: %1, y: %2, f: %3").arg(QString::number(x, 'f', 4)).arg(QString::number(y, 'f', 4)).arg(QString::number(yaw * 180.0 / M_PI, 'f', 4));
        m_encTrajectory << QPointF(x, y);
        update();
    });

    // ---------------------- Скан -----------------------
    connect(interface, &WebSocketInterface::scanReceived, this, [this](const QList<QPointF> &pointCloud) {
        if (pointCloud.isEmpty()) return;
        // m_scan = pointCloud;
        m_scan.clear();
        m_scan.resize(pointCloud.size());
        for (qsizetype i = 0; i < pointCloud.size(); ++i) {
            m_scan[i] = { pointCloud.at(i).x(), -pointCloud.at(i).y() };
        }
        update();
    });

    // ---------------------- Карта ----------------------
    connect(interface, &WebSocketInterface::mapUpdated, this,
            [this](uint32_t width, uint32_t height, float resolution,
            double ox, double oy, const QByteArray &cells_data) {
        m_map.width = width;
        m_map.height = height;
        m_map.resolution = resolution;
        m_map.origin_x = ox;
        m_map.origin_y = oy;
        m_map.data = cells_data;
        updateMapCellSize();
        update();
    });
    connect(this, &LidarMap::widthChanged, this, &LidarMap::updateMapCellSize);
    connect(this, &LidarMap::heightChanged, this, &LidarMap::updateMapCellSize);
    connect(interface, &WebSocketInterface::waypointsUpdated, this, [this](const QList<QPointF> &waypoints) {
        m_waypoints = {m_currentPos};
        m_waypoints << waypoints;
    });

    // ---------------------------------------------------
    connect(interface, &WebSocketInterface::lidarCovarianceChanged, this, [this](float a, float b, float phi) {
        // qDebug() << a << b << phi / M_PI * 180.0;
        m_covEllipse.a = a;
        m_covEllipse.b = b;
        m_covEllipse.phi = phi / M_PI * 180.0;
        update();
    });
}

void LidarMap::setScanVisible(bool visible) {
    if (m_scanVisible == visible) return;
    m_scanVisible = visible;
    emit scanVisibleChanged();
    update();
}

void LidarMap::setTrajectoryVisible(bool visible) {
    if (m_trajectoryVisible == visible) return;
    m_trajectoryVisible = visible;
    emit trajectoryVisibleChanged();
    update();
}

void LidarMap::clearTrajectory() {
    // if (m_trajectory.isEmpty()) return;
    m_trajectory.clear();
    m_encTrajectory.clear();
    m_targetPos = QPointF(NAN, NAN);
    m_waypoints.clear();
    emit trajectoryVisibleChanged();
    update();
}

void LidarMap::setWaypointsMovement(bool state) {
    if (m_waypointsMovement == state) return;
    m_waypointsMovement = state;
    if (!m_waypointsMovement) m_waypoints.clear();
    emit waypointsMovementChanged();
}

void LidarMap::clearWaypoints() {
    m_targetPos = QPointF(NAN, NAN);
    m_waypoints.clear();
    update();
}

void LidarMap::setRelative(bool relative) {
    if (m_relative == relative) return;
    m_relative = relative;
    emit relativeChanged();
    update();
}

void LidarMap::setZoom(qreal zoom) {
    if (m_zoom == zoom) return;
    m_zoom = zoom;
    emit zoomChanged();
    updateMapCellSize();
    update();
}

void LidarMap::paint(QPainter *painter) {

    if (m_keepDevicePixelRatio) {
        setTextureSize(QSize(width(), height()));
    } else {
        setTextureSize(QSize(width() * qApp->devicePixelRatio(), height() * qApp->devicePixelRatio()));
    }
    painter->translate(width(), 0.0);
    painter->scale(-1.0, 1.0);

    // size_x, size_y наоборот, так как карта повёрнута на 90 градусов
    // const qreal map_ratio = qreal(m_map.height) / qreal(m_map.width);
    // const qreal widget_ratio = width() / height();
    // const qreal cell_size = m_zoom * (map_ratio > widget_ratio ? width() / qreal(m_map.height) : height() / qreal(m_map.width));

    // const QPointF pos = QPointF(m_currentPos.x() - m_map.origin_x, m_currentPos.y() - m_map.origin_x) / m_map.resolution * cell_size;
    const QPointF pos = m_map.metersToPixels(m_currentPos);

    // painter->setRenderHint(QPainter::Antialiasing);
    painter->translate(QPointF(width(), height()) / 2.0);
    painter->rotate(-90.0);

    if (m_relative) {
        painter->rotate(-m_yaw);
        painter->translate(-pos);
    } else {
        painter->translate(QPointF(m_map.width, m_map.height) * -m_map.cell_pixel_size / 2.0);
    }
    m_painterTransform = painter->worldTransform().inverted();

    // painter->setBrush(Qt::blue);
    painter->setPen(Qt::NoPen);
    // painter->scale(-1.0, 1.0);


    if (!m_map.data.isEmpty()) {
        // painter->drawPoints(m_scanPoints);
        for (uint32_t x = 0; x < m_map.width; ++x) {
            for (uint32_t y = 0; y < m_map.height; ++y) {
                // формула для доступа к ячейке: x + y * size_x
                const int8_t cell_data = uint8_t(m_map.data.at(x + y * m_map.width));
                QColor color;
                if (cell_data != -1) {
                    uint8_t gray = (1.f - float(cell_data) / 100.f) * 180.f;
                    color = QColor(gray, gray, gray);
                    painter->setBrush(color);
                    painter->drawRect(QRectF(x * m_map.cell_pixel_size, y * m_map.cell_pixel_size,
                                             m_map.cell_pixel_size * 1.001, m_map.cell_pixel_size * 1.001));
                }
                // if (cell_data == 100) {
                //     const double mx = m_map.min_x + (x + 0.5) * m_map.resolution;
                //     const double my = m_map.min_y + (y + 0.5) * m_map.resolution;
                //     QPointF p = QPointF(mx - m_map.min_x, my - m_map.min_y) / m_map.resolution * cell_size;
                //     painter->setBrush(Qt::red);
                //     painter->drawEllipse(p, 3, 3);
                // }
            }
        }
    }

    painter->setRenderHint(QPainter::Antialiasing);

    // отрисовка траектории
    if (m_trajectoryVisible) {
        // painter->setPen(QPen(Qt::red, 2.0));
        // for (qsizetype i = 1; i < m_encTrajectory.size(); ++i) {
        //     QPointF p1 = m_map.metersToPixels(m_encTrajectory.at(i-1));
        //     QPointF p2 = m_map.metersToPixels(m_encTrajectory.at( i ));
        //     painter->drawLine(p1, p2);
        // }
        painter->setPen(QPen(Qt::blue, 2.0));
        for (qsizetype i = 1; i < m_trajectory.size(); ++i) {
            QPointF p1 = m_map.metersToPixels(m_trajectory.at(i-1));
            QPointF p2 = m_map.metersToPixels(m_trajectory.at( i ));
            painter->drawLine(p1, p2);
        }
        painter->setPen(QPen(Qt::green, 2.0));
        for (qsizetype i = 1; i < m_waypoints.size(); ++i) {
            QPointF p1 = m_map.metersToPixels(m_waypoints.at(i-1));
            QPointF p2 = m_map.metersToPixels(m_waypoints.at( i ));
            painter->drawLine(p1, p2);
            // painter->drawEllipse((m_waypoints.at(i) - QPointF(m_map.min_x, m_map.min_y)) / m_map.resolution * cell_size, 3, 3);
        }
    }
    painter->setPen(QPen(Qt::black, 0));
    painter->setBrush(Qt::green);
    if (!std::isnan(m_targetPos.x())) {
        // painter->drawEllipse((m_targetPos - QPointF(m_map.origin_x, m_map.origin_y)) / m_map.resolution * cell_size, 3, 3);
        painter->drawEllipse(m_map.metersToPixels(m_targetPos), 3, 3);
    }
    painter->translate(pos);
    painter->rotate(m_yaw + m_covEllipse.phi);

    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(200, 0, 0));
    qreal a = m_covEllipse.a / m_map.resolution * m_map.cell_pixel_size * 10;
    qreal b = m_covEllipse.b / m_map.resolution * m_map.cell_pixel_size * 10;
    painter->drawEllipse(QRectF(-a, -b, a * 2.f, b * 2.0));

    painter->rotate(-m_covEllipse.phi);

    // отрисовка скана
    if (m_scanVisible) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0, 0, 160));
        for (auto &point : m_scan) {
            painter->drawEllipse(point / m_map.resolution * m_map.cell_pixel_size, 1.6, 1.6);
        }
    }

    // отрисовка стрелки
    painter->setPen(QPen(Qt::black, 1.2));
    painter->setBrush(Qt::red);
    QPolygonF arrow{QPointF(0.0, 0.0), QPointF(24.0, 10.0), QPointF(0.0, 20.0), QPointF(6.8, 10.0)};
    arrow.translate(-arrow.boundingRect().width() / 2.0, -arrow.boundingRect().height() / 2.0);
    painter->drawPolygon(arrow);
}

void LidarMap::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        // const qreal map_ratio = qreal(m_map.height) / qreal(m_map.width);
        // const qreal widget_ratio = width() / height();
        // const qreal cell_size = m_zoom * (map_ratio > widget_ratio ? width() / qreal(m_map.width) : height() / qreal(m_map.height));
        // m_targetPos = m_painterTransform.map(event->position() * qApp->devicePixelRatio()) *
        //         m_map.resolution / cell_size + QPointF(m_map.origin_x, m_map.origin_y);
        m_targetPos = m_map.pixelsToMeters(m_painterTransform.map(event->position() * qApp->devicePixelRatio()));
        auto interface = qobject_cast<WebSocketInterface*>(AppGlobal::instance()->interface());
        if (m_waypointsMovement) {
            // if (m_waypoints.empty()) m_waypoints << m_currentPos;
            // m_waypoints << m_targetPos;
            interface->addWaypoint(m_targetPos.x(), m_targetPos.y(), std::atan2(m_targetPos.y(), m_targetPos.x()));
        } else {
            interface->setWaypoint(m_targetPos.x(), m_targetPos.y(), std::atan2(m_targetPos.y(), m_targetPos.x()));
        }
        update();
    }
}

void LidarMap::updateMapCellSize() {
    // size_x, size_y наоборот, так как карта повёрнута на 90 градусов
    const qreal map_ratio = qreal(m_map.height) / qreal(m_map.width);
    const qreal widget_ratio = width() / height();
    m_map.cell_pixel_size = m_zoom * (map_ratio > widget_ratio ? width() / qreal(m_map.height) : height() / qreal(m_map.width));
}
