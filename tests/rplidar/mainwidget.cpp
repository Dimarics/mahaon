#include "mainwidget.h"
#include "ui_mainwidget.h"
#include <QPainter>
#include <QWheelEvent>

MainWidget::MainWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MainWidget)
{
    ui->setupUi(this);
}

MainWidget::~MainWidget()
{
    delete ui;
}


void MainWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);

    painter.fillRect(0, 0, width(), height(), Qt::black);

    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(width() / 2.0, height() / 2.0);

    const qreal k = qreal(width() > height() ? height() : width()) / 8.4 / 2.0 * m_zoom;

    // разметка
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(127, 127, 127), 0));
    // окружности
    painter.drawEllipse(QPointF(0.0, 0.0), 2.0 * k, 2.0 * k);
    painter.drawEllipse(QPointF(0.0, 0.0), 4.0 * k, 4.0 * k);
    painter.drawEllipse(QPointF(0.0, 0.0), 6.0 * k, 6.0 * k);
    painter.drawEllipse(QPointF(0.0, 0.0), 8.0 * k, 8.0 * k);
    // линии
    for (uint8_t i = 0; i < 6; ++i) {
        const qreal angle = i * M_PI / 6.0;
        const qreal x = -8.0 * k * cos(angle);
        const qreal y =  8.0 * k * sin(angle);
        painter.drawLine(QLineF(-x, -y, x, y));
    }

    //
    painter.rotate(-90);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::green);
    // painter->drawPoints(m_scanPoints);

    for (QPointF &scan_point : m_scanPoints) {
        painter.drawEllipse(scan_point * k, 1.6, 1.6);
    }

    painter.setBrush(Qt::red);
    painter.setPen(QPen(Qt::white, 1.2));
    // painter->drawEllipse(QPointF(0, 0), 3.6, 3.6);
    // width: 24; height: 28.8
    QPolygonF arrow{QPointF(0.0, 0.0), QPointF(24.0, 10.0), QPointF(0.0, 20.0), QPointF(6.8, 10.0)};
    arrow.translate(-arrow.boundingRect().width() / 2.0, -arrow.boundingRect().height() / 2.0);
    painter.drawPolygon(arrow);
}

void MainWidget::wheelEvent(QWheelEvent *wheel)
{
    // += event.angleDelta.y / 1200
    m_zoom += wheel->angleDelta().y() / 1200.0;
}
