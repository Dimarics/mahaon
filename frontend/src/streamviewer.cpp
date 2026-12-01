#include "streamviewer.h"
#include "appglobal.h"
#include <QTimer>
#include <QTcpSocket>

#ifdef __EMSCRIPTEN__
#include "appglobal.h"
#endif

StreamViewer::StreamViewer(QQuickItem *parent) : ImageViewer(parent),
    m_webSocket(new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this))
    //m_tcpSocket(new QTcpSocket(this))
{
    setKeepDevicePixelRatio(false);

#ifdef __EMSCRIPTEN__
    QMetaObject::invokeMethod(this, [this] {
        m_webSocket->open(QUrl(QString("ws://%1:%2/camera").arg(AppBackend::instance()->webServerAddress()).arg(8081)));
    }, Qt::QueuedConnection);
#else
    // m_webSocket->open(QUrl(QString("ws://%1:8081/").arg(app_config::server_ip) + m_uri));
    // m_webSocket->open(QUrl("ws://localhost:8081/camera"));
#endif
    connect(m_webSocket, &QWebSocket::binaryMessageReceived, this, [this](const QByteArray &frame) {
        // qDebug() << frame;
        setImageFromData(frame);
        //m_webSocket->sendBinaryMessage("OK");
        //cv::Mat mat = cv::imdecode(std::vector<uchar>(frame.begin(), frame.end()), cv::IMREAD_COLOR);
        //cv::imshow("a", mat);
    });
    QTimer *connectTimer = new QTimer(this);
    connectTimer->setInterval(1000);
    connect(connectTimer, &QTimer::timeout, this, [this] {
        if (m_webSocket->state() == QAbstractSocket::UnconnectedState) {
            m_webSocket->open(m_webSocket->requestUrl());
        }
    });
    connectTimer->start();
}

void StreamViewer::setUri(const QString &uri) {
    if (m_uri == uri) return;
    m_uri = uri;
    if (m_webSocket->state() != QAbstractSocket::UnconnectedState) m_webSocket->disconnected();
    m_webSocket->open(QUrl(QString("ws://%1:8081/").arg(app_config::server_ip) + m_uri));
    emit uriChanged();
}
