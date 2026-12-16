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
    void planning(const VecF &start, const VecF &goal);
    std::deque<VecF> &path() { return m_waypoints; }

private:
    VecF m_pos;
    VecF m_X;
    std::shared_ptr<CostMap> m_costmap;
    std::deque<VecF> m_waypoints;
    bool lineIntersectsCircle(const VecF &A, const VecF &B, const VecF &O, double R, VecF *X = nullptr);
    bool lineBlocked(const VecF &from, const VecF &to);
    bool pathBlocked();
    void loockhead();
};

#endif // NAVIGATOR_H
