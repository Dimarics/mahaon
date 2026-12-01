#ifndef NAVIGATOR_H
#define NAVIGATOR_H

#include "costmap.h"
#include <deque>

class Navigator
{
public:
    Navigator(std::shared_ptr<CostMap> costmap);
    void setPos(const VecF &pos);
    VecF pos() const { return m_pos; }
    VecF X() const { return m_X; }
    double loockhead() const { return _loockhead; }
    void planning(const VecF &start, const VecF &goal);
    std::deque<VecF> &path() { return m_waypoints; }

private:
    double _loockhead = 0.75 / 0.005;
    double _reach_distance = 0.18 / 0.005;

    VecF m_pos;
    VecF m_X;
    std::shared_ptr<CostMap> m_costmap;
    std::deque<VecF> m_waypoints;
    bool lineIntersectsCircle(const VecF &A, const VecF &B, const VecF &O, double R, VecF *X);
};

#endif // NAVIGATOR_H
