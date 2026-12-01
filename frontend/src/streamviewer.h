#ifndef STREAMVIEWER_H
#define STREAMVIEWER_H

#include "imageviewer.h"
#include <QWebSocket>

class StreamViewer : public ImageViewer
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString uri READ uri WRITE setUri NOTIFY uriChanged)
public:
    StreamViewer(QQuickItem *parent = nullptr);
    void setUri(const QString &uri);
    inline QString uri() const { return m_uri; }

private:
    QString m_uri;
    QWebSocket *m_webSocket;

signals:
    void uriChanged();
};

#endif // STREAMVIEWER_H
