#ifndef COSTMAPWIDGET_H
#define COSTMAPWIDGET_H

#include <QWidget>
// #include "point.h"
#include "costmap.h"
#include "gridmap.h"
// #include "navfn.hpp"
#include "navigator.h"

class CostmapWidget : public QWidget
{
    Q_OBJECT
public:
    CostmapWidget(QWidget *parent = nullptr);

private:
    VecF m_start;
    VecF m_goal;
    std::shared_ptr<GridMap> m_gridMap;
    std::shared_ptr<CostMap> m_costMap;
    // NavFn m_navfnPlanner;
    Navigator m_navigator;
    QTimer *m_timer;
    std::chrono::steady_clock::time_point m_timestamp;

    void calculateThetaStar();

    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
};

#endif // COSTMAPWIDGET_H
