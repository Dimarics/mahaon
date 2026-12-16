#ifndef MAINWIDGET_H
#define MAINWIDGET_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWidget; }
QT_END_NAMESPACE

class MainWidget : public QWidget
{
    Q_OBJECT

public:
    MainWidget(QWidget *parent = nullptr);
    ~MainWidget();

private:
    Ui::MainWidget *ui;
    bool m_keepDevicePixelRatio = true;
    qreal m_zoom = 1.0;
    std::vector<QPointF> m_scanPoints;
    void paintEvent(QPaintEvent*) override;
    void wheelEvent(QWheelEvent*) override;

public slots:
    inline void setPoints(const std::vector<QPointF> &points) { m_scanPoints = points; repaint(); }
};
#endif // MAINWIDGET_H
