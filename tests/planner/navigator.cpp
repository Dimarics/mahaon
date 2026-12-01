#include "navigator.h"
#include "qdebug.h"
#include "theta_star.hpp"

Navigator::Navigator(std::shared_ptr<CostMap> costmap)
    : m_pos(NAN, NAN)
    , m_X(NAN, NAN)
    , m_costmap(costmap)
{

}

void Navigator::setPos(const VecF &pos) {
    m_pos = pos;
    for (double loockhead = _loockhead; loockhead >= _reach_distance; loockhead /= 2.0) {
        VecF X(NAN, NAN);
        // ищем пересечение loockhead линии от текущей позиции до первой точки
        lineIntersectsCircle({m_pos.x, m_pos.y}, {m_waypoints[0].x, m_waypoints[0].y}, {m_pos.x, m_pos.y}, loockhead, &X);
        if (!std::isnan(X.x)) {
            m_waypoints[0].x = X.x;
            m_waypoints[0].y = X.y;
            m_X = X;
            break;
        }
        // ищем пересечение loockhead с отрезком пути
        for (size_t i = 1; i < m_waypoints.size(); ++i) {
            lineIntersectsCircle({m_waypoints[i-1].x, m_waypoints[i-1].y}, {m_waypoints[i].x, m_waypoints[i].y}, {m_pos.x, m_pos.y}, loockhead, &X);
            if (!std::isnan(X.x)) {
                m_waypoints.erase(m_waypoints.begin(), m_waypoints.begin() + i);
                m_waypoints.push_front(X);
                m_X = X;
                break;
            }
        }
        if (!std::isnan(X.x)) break;
    }
}

void Navigator::planning(const VecF &start, const VecF &goal) {
    std::vector<VecF> waypoints;
    ThetaStar planner(m_costmap.get());
    planner.setStartAndGoal(start, goal);
    planner.generatePath(waypoints);
    // m_path = std::deque<VecF>(path.begin(), path.end());
    m_waypoints = std::deque<VecF>(waypoints.begin(), waypoints.end());
}

bool Navigator::lineIntersectsCircle(const VecF &A, const VecF &B, const VecF &O, double R, VecF *X) {
    const double R2 = R * R;
    const VecF AB = B - A;
    const double abLenSq = AB.lengthSq();

    const VecF f = A - O;                 // A относительно центра
    const double dA = f.lengthSq();

    // Вырожденный отрезок: A == B
    if (abLenSq == 0.0) {
        // пересечение есть только если точка на границе (касание)
        if (dA == R2) {
            if (X) *X = A;
            return true;
        }
        return false;
    }

    const double c = dA - R2;
    const double b = 2.0 * f.dot(AB);
    const double a = abLenSq;

    // Если оба конца строго внутри — пересечения нет (быстрая проверка)
    // dB = dA + 2*f.dot(AB) + abLenSq = c + R2 + b + a
    const double dB = dA + b + a;
    if (dB < R2 && c < 0.0) return false;

    // Корни уравнения a*t² + b*t + c = 0
    // Устойчивое вычисление: q = -(b + sign(b)*sqrt(D)) / 2
    const double disc = b * b - 4.0 * a * c;

    if (disc < 0.0) {
        // Касания нет. Но если один конец внутри — теоретически невозможно,
        // значит оба снаружи → нет пересечения.
        return false;
    }

    // Если X не нужен — достаточно проверить, что на [0,1] есть корень
    if (!X) {
        if (c <= 0.0 || dB <= R2) return true; // один конец внутри/на границе
        // оба снаружи: проверяем, что вершина (t_vert) внутри [0,1] и D>=0
        const double tVert = -b / (2.0 * a);
        return tVert >= 0.0 && tVert <= 1.0;
    }

    // --- Вычисление точки пересечения ---
    if (disc == 0.0) {
        // Касание: единственный корень
        double t = -b / (2.0 * a);
        if (t < 0.0) t = 0.0; else if (t > 1.0) t = 1.0;
        *X = A + AB * t;
        return true;
    }

    const double sq = std::sqrt(disc);
    const double q = -0.5 * (b + (b >= 0.0 ? sq : -sq));
    double t1 = q / a;
    double t2 = (q != 0.0) ? (c / q) : t1;
    if (t1 > t2) std::swap(t1, t2);

    // Выбираем второй корень из [0,1] (ближайший к B)
    double t;
    if (t2 >= 0.0 && t2 <= 1.0) t = t2;
    else if (t1 >= 0.0 && t1 <= 1.0)      t = t1;
    else {
        // Оба корня вне [0,1]. Пересечение возможно только если отрезок
        // целиком внутри (тогда корни по обе стороны) — но мы уже отсеяли
        // «оба внутри» выше через dB и c. Значит пересечения нет.
        return false;
    }
    *X = A + AB * t;
    return true;
}
