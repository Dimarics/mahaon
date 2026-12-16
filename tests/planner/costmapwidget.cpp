#include "costmapwidget.h"
#include "config.h"
// #include "qelapsedtimer.h"
#include <QPainter>
#include <QMouseEvent>
#include <QTimer>

CostmapWidget::CostmapWidget(QWidget *parent)
    : QWidget{parent}
    , m_start(NAN, NAN)
    , m_gridMap(std::make_shared<GridMap>(250, 200, 0.05))
    // , m_navfnPlanner(m_gridMap->width(), m_gridMap->height())
    , m_costMap(std::make_shared<CostMap>())
    , m_navigator(m_costMap)
{
    setMinimumSize(m_gridMap->width() * m_gridMap->resolution() * _scale,
                   m_gridMap->height() * m_gridMap->resolution() * _scale);
    // resize(m_gridMap->width() * m_gridMap->resolution() * _scale,
    //        m_gridMap->height() * m_gridMap->resolution() * _scale);

    m_costMap->setGridMap(m_gridMap);

    m_timer = new QTimer(this);
    m_timer->setInterval(30);
    m_timer->callOnTimeout(this, [this]() {
        if (m_navigator.path().empty()) {
            m_timer->stop();
            return;
        }
        const double speed = 0.15;

        VecF u = (m_navigator.path()[0] - m_navigator.pos()).norm();
        double k_decel_min = 1.0;
        int side = std::ceil(_inflation_radius / m_gridMap->resolution());
        Vec map_pos = m_costMap->worldToMap(m_navigator.pos());
        for (int x = -side; x <= side * 2; ++x) {
            for (int y = -side; y <= side * 2; ++y) {
                Vec cell = Vec(x, y) + map_pos;
                if (m_costMap->getCost(cell) != CostMap::LETHAL_OBSTACLE)
                    continue;
                VecF obs = m_costMap->mapToWorld(cell);
                VecF n = (obs - m_navigator.pos()).norm();
                double c = n.dot(u);
                double _obs_dir_weight = 0.8;
                double w_dir = _obs_dir_weight + (1.0 - _obs_dir_weight) * (1.0 + c) / 2.0;
                double k_decel = 1.0 - w_dir * double(m_costMap->getCost(map_pos)) / double(CostMap::LETHAL_OBSTACLE);
                k_decel_min = std::min(k_decel, k_decel_min);
            }
        }
        auto current_time = std::chrono::steady_clock::now();
        double dt =  (current_time - m_timestamp).count() / 1e9;
        // qDebug() << dt;
        m_navigator.setPos(m_navigator.pos() + u * speed * k_decel_min * dt);
        m_timestamp = current_time;
        repaint();
    });
}

void CostmapWidget::calculateThetaStar() {
    if (std::isnan(m_start.x)) return;
    m_navigator.planning(m_start, m_goal);
}

void CostmapWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(0, 0, width(), height(), QColor(33, 40, 48));
    VecF pos = m_navigator.pos() * _scale;
    std::vector<VecF> waypoints(m_navigator.path().size());
    for (size_t i = 0; i < waypoints.size(); ++i) {
        waypoints[i] = m_navigator.path()[i] * _scale;
    }

    // отрисовка препятствий
    auto cost = m_costMap->cost();
    painter.setPen(Qt::NoPen);
    for (size_t i = 0; i < cost.size(); ++i) {
        if (cost[i] == CostMap::LETHAL_OBSTACLE) {
            painter.setBrush(QColor(127, 127, 127));
        } else {
            painter.setBrush(QColor(0, 0, 255, cost[i]));
        }
        qreal side = m_gridMap->resolution() * _scale;
        auto obs_pos = m_gridMap->indexToWorld(i) * _scale;
        int x = obs_pos.x;
        int y = obs_pos.y;
        painter.drawRect(QRectF((x - side / 2.0), y - side / 2.0, side, side));
    }
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(Qt::red, 0.0));
    painter.setBrush(Qt::NoBrush);
    for (size_t i = 0; i < cost.size(); ++i) {
        if (cost[i] == CostMap::LETHAL_OBSTACLE) {
            auto obs_pos = m_gridMap->indexToWorld(i) * _scale;
            int x = obs_pos.x;
            int y = obs_pos.y;
            painter.drawEllipse(QPointF(x, y), _safe_distance * _scale, _safe_distance * _scale);
        }
    }

    if (!std::isnan(m_start.x)) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(Qt::green, 2.0));
        if (!std::isnan(pos.x) && !waypoints.empty()) {
            painter.drawLine(QPointF(pos.x, pos.y),
                             QPointF(waypoints.front().x, waypoints.front().y));
        }
        for (size_t i = 1; i < waypoints.size(); ++i) {
            painter.drawLine(QPointF(waypoints[i-1].x, waypoints[i-1].y),
                             QPointF(waypoints[i].x, waypoints[i].y));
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
        painter.setPen(QPen(QColor(255, 127, 0), 0.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(QPointF(m_start.x * _scale, m_start.y * _scale),
                         QPointF(m_goal.x * _scale, m_goal.y * _scale));
    }
    if (!std::isnan(pos.x)) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::gray);
        painter.drawEllipse(QPointF(pos.x, pos.y), 3, 3);

        painter.setPen(QPen(Qt::gray, 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(pos.x, pos.y), _loockhead * _scale, _loockhead * _scale);
    }
    if (!std::isnan(m_navigator.X().x)) {
        painter.setPen(QPen(Qt::black, 0.0));
        painter.setBrush(Qt::red);
        painter.drawEllipse(QPointF(m_navigator.X().x * _scale, m_navigator.X().y * _scale), 3, 3);
    }
}

void CostmapWidget::mousePressEvent(QMouseEvent *event) {
    VecF pos = VecF{event->position().x(), event->position().y()} / _scale;
    if (event->buttons() & Qt::LeftButton) {
        if (event->modifiers() & Qt::ControlModifier) {
            m_navigator.setPos(pos);
            m_timer->start();
            m_timestamp = std::chrono::steady_clock::now();
        } else {
            m_start = pos;
            m_goal = pos;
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
        m_gridMap->setCellInPos(pos.x, pos.y, 100);
        m_costMap->updateCost();
        calculateThetaStar();
        repaint();
    }
}

void CostmapWidget::mouseMoveEvent(QMouseEvent *event) {
    VecF pos = VecF{event->position().x(), event->position().y()} / _scale;
    if (event->buttons() & Qt::LeftButton) {
        if (event->modifiers() & Qt::ControlModifier) {
            // m_navigator.setPos(pos);
        } else {
            m_goal = pos;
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
        m_gridMap->setCellInPos(pos.x, pos.y, 100);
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
