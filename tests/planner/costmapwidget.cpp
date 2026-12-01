#include "costmapwidget.h"
// #include "qelapsedtimer.h"
#include <QPainter>
#include <QMouseEvent>
#include <QTimer>

CostmapWidget::CostmapWidget(QWidget *parent)
    : QWidget{parent}
    , m_start(NAN, NAN)
    , m_gridMap(std::make_shared<GridMap>(250, 200, 10.0))
    // , m_navfnPlanner(m_gridMap->width(), m_gridMap->height())
    , m_costMap(std::make_shared<CostMap>())
    , m_navigator(m_costMap)
{
    setMinimumSize(m_gridMap->width() * m_gridMap->resolution(), m_gridMap->height() * m_gridMap->resolution());
    resize(m_gridMap->width() * m_gridMap->resolution(), m_gridMap->height() * m_gridMap->resolution());

    m_costMap->setGridMap(m_gridMap);
}

void CostmapWidget::calculateThetaStar() {
    if (std::isnan(m_start.x)) return;
    m_navigator.planning(m_start, m_goal);
}

void CostmapWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(0, 0, width(), height(), QColor(33, 40, 48));

    // отрисовка препятствий
    auto cost = m_costMap->cost();
    for (size_t i = 0; i < cost.size(); ++i) {
        painter.setPen(Qt::NoPen);
        if (cost.at(i) == CostMap::LETHAL_OBSTACLE) {
            painter.setBrush(QColor(127, 127, 127));
        } else {
            painter.setBrush(QColor(0, 0, 255, cost.at(i)));
        }
        qreal side = m_gridMap->resolution();
        auto pos = m_gridMap->indexToWorld(i);
        int x = pos.x;
        int y = pos.y;
        painter.drawRect(QRectF(x - side / 2.0, y - side / 2.0, side, side));
    }
    painter.setRenderHint(QPainter::Antialiasing);
    if (!std::isnan(m_start.x)) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(Qt::green, 2.0));
        for (size_t i = 1; i < m_navigator.path().size(); ++i) {
            painter.drawLine(QPointF(m_navigator.path()[i-1].x, m_navigator.path()[i-1].y),
                             QPointF(m_navigator.path()[i].x, m_navigator.path()[i].y));
        }
        // navfn
        // painter.setPen(QPen(Qt::red, 2.0));
        // int path_len = m_navfnPlanner.calcPath(m_gridMap->width() * m_gridMap->width());
        // if (path_len > 0) {
        //     float* path_x = m_navfnPlanner.getPathX();
        //     float* path_y = m_navfnPlanner.getPathY();
        //     for (int i = 1; i < path_len; ++i) {
        //         auto p1 = m_gridMap->mapToWorld(path_x[i-1], path_y[i-1]);
        //         auto p2 = m_gridMap->mapToWorld(path_x[i], path_y[i]);
        //         painter.drawLine(QPointF(p1.x, p1.y), QPointF(p2.x, p2.y));
        //     }
        // }
        // -----
        painter.setPen(QPen(QColor(255, 127, 0), 2.0));
        painter.setBrush(Qt::NoBrush);
        if (!std::isnan(m_navigator.pos().x)) {
            painter.drawLine(QPointF(m_navigator.pos().x, m_navigator.pos().y),
                             QPointF(m_navigator.path().front().x, m_navigator.path().front().y));
        }
        painter.drawLine(QPointF(m_start.x, m_start.y), QPointF(m_goal.x, m_goal.y));
    }
    if (!std::isnan(m_navigator.pos().x)) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::gray);
        painter.drawEllipse(QPointF(m_navigator.pos().x, m_navigator.pos().y), 3, 3);

        painter.setPen(QPen(Qt::gray, 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(m_navigator.pos().x, m_navigator.pos().y),
                            m_navigator.loockhead(), m_navigator.loockhead());
    }
    if (!std::isnan(m_navigator.X().x)) {
        painter.setPen(QPen(Qt::black, 0.0));
        painter.setBrush(Qt::red);
        painter.drawEllipse(QPointF(m_navigator.X().x, m_navigator.X().y), 3, 3);
    }
}

void CostmapWidget::mousePressEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        if (event->modifiers() & Qt::ControlModifier) {
            m_navigator.setPos({event->position().x(), event->position().y()});
        } else {
            m_start = {event->position().x(), event->position().y()};
            m_goal = {event->position().x(), event->position().y()};
            m_navigator.path().clear();
            // navfn
            // auto start_cell_p = m_gridMap->worldToMap(event->position().x(), event->position().y());
            // int start_cell[2] = {start_cell_p.x, start_cell_p.y};
            // m_navfnPlanner.setStart(start_cell);
            // ------
        }
        repaint();
    }
    if (event->buttons() & Qt::RightButton) {
        m_gridMap->setCellInPos(event->position().x(), event->position().y(), 100);
        m_costMap->updateCost();
        calculateThetaStar();
        repaint();
    }
}

void CostmapWidget::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        if (event->modifiers() & Qt::ControlModifier) {
            m_navigator.setPos({event->position().x(), event->position().y()});
        } else {
            m_goal = {event->position().x(), event->position().y()};
            calculateThetaStar();
            // navfn
            // m_navfnPlanner.setCostmap(m_costMap.cost().data());
            // auto goal_cell_p = m_gridMap->worldToMap(event->position().x(), event->position().y());
            // int goal_cell[2] = {goal_cell_p.x, goal_cell_p.y};
            // m_navfnPlanner.setGoal(goal_cell);
            // bool found = m_navfnPlanner.calcNavFnDijkstra([](){ return false; });
            // -----
        }
        repaint();
    }
    if (event->buttons() & Qt::RightButton) {
        m_gridMap->setCellInPos(event->position().x(), event->position().y(), 100);
        m_costMap->updateCost();
        calculateThetaStar();
        repaint();
    }
}

void CostmapWidget::keyPressEvent(QKeyEvent *event) {
    switch (event->key()) {
    case Qt::Key_Backspace:
    case Qt::Key_Delete:
        m_gridMap->setData(std::vector<int8_t>(m_gridMap->data().size(), 0));
        m_costMap->updateCost();
        m_start.x = NAN;
        repaint();
        break;
    case Qt::Key_Space:
        break;
    default:
        break;
    }
}
