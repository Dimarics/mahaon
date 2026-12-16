#include "mahaon/navigator.h"
#include "mahaon/mahaon.h"
#include <algorithm>
#include <cmath>
#include <iostream>

Navigator::Navigator()
    : m_goalReached(true)
    , m_pos{0, 0, 0}
    , m_laserScan(nullptr)
    , m_pwmChangedCallback([](int32_t, int32_t){})
    , m_waypointsChanged([](const std::deque<Position>&){})
    , m_planUpdateRequest([](const Position &goal){})
{
    YAML::Node vehicle_config = mahaon::params["vehicle"];
    YAML::Node nav_config = mahaon::params["navigation"];
    _robot_radius        = vehicle_config["robot_radius"].as<double>(0.15);
    _wheel_base          = vehicle_config["wheel_base"].as<double>(1.0);
    _wheel_d             = vehicle_config["wheel_d"].as<double>(1.0);
    _max_lin_vel         = vehicle_config["max_linear_velocity"].as<double>(0.0);
    _max_ang_vel         = vehicle_config["max_angular_velocity"].as<double>(0.0) / 180.0 * M_PI;
    _k_pwm               = vehicle_config["k_pwm"].as<double>(1.0);

    _influence_r         = nav_config["influence_radius"].as<double>(_robot_radius * 5.0);
    _safe_distance       = nav_config["safe_distance"].as<double>(_robot_radius * 1.1);
    _cost_scaling_factor = nav_config["cost_scaling_factor"].as<double>(8.0);
    _obs_dir_weight      = nav_config["obs_dir_weight"].as<double>(0.6);

    _reach_distance      = nav_config["reach_distance"].as<double>(_robot_radius * 0.3);
    _kp_lin              = nav_config["kp_lin"].as<double>(1.0);
    _kp_ang              = nav_config["kp_ang"].as<double>(1.0);
    _max_angle_error     = nav_config["max_angle_error"].as<double>(20.0) / 180.0 * M_PI;
    _loockhead           = nav_config["loockhead"].as<double>(_robot_radius * 3.0);
}

void Navigator::setWaypoint(double x, double y) {
    m_waypoints.clear();
    addWaypoint(x, y);
}

void Navigator::addWaypoint(double x, double y) {
    m_goalReached = false;
    m_waypoints.push_back({x, y, 0});
    m_waypointsChanged(m_waypoints);
}

/*
void Navigator::addWaypoints(const std::vector<Position> &waypoints) {
    m_goalReached = false;

    Position back_point = m_pos;
    if (!m_waypoints.empty()) back_point = m_waypoints.back();

    for (auto &waypoint : waypoints) {
        if (pathBlocked({back_point.x, back_point.y}, {waypoint.x, waypoint.y})) {

        } else {
            m_waypoints.push(waypoint);
        }
    }

    std::queue<Position> _waypoints = m_waypoints;
    std::vector<Position> waypoints_vec;
    while(!_waypoints.empty()) {
        waypoints_vec.push_back(_waypoints.front());
        _waypoints.pop();
    }
    m_waypointsChanged(waypoints_vec);
    m_timestamp = std::chrono::steady_clock::now();
}
*/

void Navigator::clearWaypoints() {
    m_goalReached = true;
    m_waypoints.clear();
    m_waypointsChanged(m_waypoints);
}

void Navigator::updatePos(double x, double y, double yaw) {
    m_pos.x = x;
    m_pos.y = y;
    m_pos.yaw = yaw;
    if (!m_goalReached) moveToPoint();
}

void Navigator::updateObstacles(const sensor_msgs::msg::LaserScan::SharedPtr &laser_scan) {
    m_laserScan = laser_scan;
    // std::cout << "[navigator] duration: "
    //           << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_timestamp)
    //           << std::endl;
    // std::cout << "[navigator] path blocked: " << pathBlocked() << std::endl;
    if (!m_planning && std::chrono::duration_cast<std::chrono::milliseconds>
            (std::chrono::steady_clock::now() - m_timestamp).count() > 200 && pathBlocked()) {
        std::cout << "[navigator] path blocked, replanning..." << std::endl;
        m_timestamp = std::chrono::steady_clock::now();
        m_planUpdateRequest(m_waypoints.back());
        // clearWaypoints();
    }
}

void Navigator::updateMap(const nav_msgs::msg::OccupancyGrid::SharedPtr &map) {
    m_mapObstacles.clear();
    for (uint32_t x = 0; x < map->info.width; ++x) {
        for (uint32_t y = 0; y < map->info.height; ++y) {
            // формула для доступа к ячейке: x + y * size_x
            const int8_t cell_data = uint8_t(map->data.at(x + y * map->info.width));
            if (cell_data == 100) {
                const double mx = map->info.origin.position.x + (x + 0.5) * map->info.resolution;
                const double my = map->info.origin.position.y + (y + 0.5) * map->info.resolution;
                m_mapObstacles.push_back(VecF(mx, my));
            }
        }
    }
}

void Navigator::setTwist(double lin_vel, double ang_vel) {
    // VecF u = VecF(1, 0); // VecF u = VecF(lin_vel, 0).norm();
    if (m_laserScan) {
        double k_decel_min = 1.0;
        for (size_t i = 0; i < m_laserScan->ranges.size(); ++i) {
            double range = m_laserScan->ranges[i];
            if (m_laserScan->ranges[i] < m_laserScan->range_min || m_laserScan->ranges[i] > _influence_r ||
                    range > _influence_r)
                continue;
            double angle = m_laserScan->angle_min + i * m_laserScan->angle_increment;
            double c = cos(lin_vel > 0 ? angle : angle - M_PI); // cos(obs_ang - motion_ang)
            if (c > 0 && range < _safe_distance) {
                k_decel_min = 0.0;
                break;
            }
            double w_dir = _obs_dir_weight + (1.0 - _obs_dir_weight) * (1.0 + c) / 2.0;
            double cost = std::clamp(std::exp(-_cost_scaling_factor * (range - _safe_distance)), 0.0, 1.0);
            double k_decel = 1.0 - w_dir * cost;
            k_decel_min = std::min(k_decel, k_decel_min);
        }
        lin_vel *= k_decel_min;
    }
    double left_speed  = lin_vel - ang_vel * _wheel_base / 2.0;
    double right_speed = lin_vel + ang_vel * _wheel_base / 2.0;
    double to_rpm = 60.0 / (M_PI * _wheel_d);
    int16_t left_motor_pwm = left_speed * to_rpm * _k_pwm;
    int16_t right_motor_pwm = right_speed * to_rpm * _k_pwm;
    m_pwmChangedCallback(left_motor_pwm, right_motor_pwm);
    // std::cout << "[navigator] left pwm: " << left_motor_pwm << " | right pwm: " << right_motor_pwm << std::endl;
}

void Navigator::setTwistPersent(double lin_vel, double ang_vel) {
    // std::cout << "[navigator] lin per: " << lin_vel << " | ang per: " << ang_vel << std::endl;
    setTwist(_max_lin_vel / 100.0 * lin_vel, _max_ang_vel / 100.0 * ang_vel);
}

double Navigator::angleDistance(double from, double to) {
    double da = to - from;
    if (da > M_PI) da -= 2.0 * M_PI;
    if (da < -M_PI) da += 2.0 * M_PI;
    return da;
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

bool Navigator::lineBlocked(const VecF &from, const VecF &to) {
    if (!m_laserScan) return false;
    uint8_t coincidence = 0;
    VecF u = (to - from).norm();
    for (size_t i = 0; i < m_laserScan->ranges.size(); ++i) {
        double range = m_laserScan->ranges[i];
        if (range > m_laserScan->range_min && range < m_laserScan->range_max) {
            double angle = m_laserScan->angle_min + i * m_laserScan->angle_increment;
            double f = m_pos.yaw + angle;
            double x = m_pos.x + range * cos(f);
            double y = m_pos.y + range * sin(f);
            VecF n = VecF(x - m_pos.x, y - m_pos.y).norm();
            double c = n.dot(u);
            if (c > 0 && lineIntersectsCircle(from, to, {x, y}, _safe_distance)) {
                ++coincidence;
                if (coincidence == 3) return true;
            }
        }
    }
    return false;
}

bool Navigator::pathBlocked() {
    if (m_waypoints.empty()) return false;
    if (lineBlocked({m_pos.x, m_pos.y}, {m_waypoints[0].x, m_waypoints[0].y})) {
        return true;
    }
    for (size_t i = 1; i < m_waypoints.size(); ++i) {
        if (lineBlocked({m_waypoints[i-1].x, m_waypoints[i-1].y}, {m_waypoints[i].x, m_waypoints[i].y})) {
            return true;
        }
    }
    return false;
}

void Navigator::moveToPoint() {
    // находим пересечение пути с окружностью радиусом loockhead
    /*
    VecF X(NAN, NAN);
    for (double loockhead = _loockhead; loockhead >= _reach_distance && std::isnan(X.x); loockhead /= 2.0) {
        if (!m_waypoints.empty()) {
            // ищем пересечение loockhead линии от текущей позиции до первой точки
            lineIntersectsCircle({m_pos.x, m_pos.y}, {m_waypoints[0].x, m_waypoints[0].y}, {m_pos.x, m_pos.y}, loockhead, &X);
            if (!std::isnan(X.x) && !lineBlocked({m_pos.x, m_pos.y}, X)) {
                m_waypoints[0].x = X.x;
                m_waypoints[0].y = X.y;
                break;
            }
        }
        // ищем пересечение loockhead с отрезком пути
        for (size_t i = 1; i < m_waypoints.size(); ++i) {
            lineIntersectsCircle({m_waypoints[i-1].x, m_waypoints[i-1].y}, {m_waypoints[i].x, m_waypoints[i].y}, {m_pos.x, m_pos.y}, loockhead, &X);
            if (!std::isnan(X.x) && !lineBlocked({m_pos.x, m_pos.y}, X)) {
                m_waypoints.erase(m_waypoints.begin(), m_waypoints.begin() + i-1);
                m_waypoints[0].x = X.x;
                m_waypoints[0].y = X.y;
                break;
            }
        }
    }
    */

    // loockhead();

    const double dx = m_waypoints.front().x - m_pos.x;
    const double dy = m_waypoints.front().y - m_pos.y;
    // const double dx = m_targetPos.x - m_pos.x;
    // const double dy = m_targetPos.y - m_pos.y;
    const double near_dist = std::hypot(dx, dy);
    // std::cout << "=====================================" << std::endl;
    // std::cout << "target distance: " << distance
    //           << "; target x: " << m_targetPos.x
    //           << "; target y: " << m_targetPos.y << std::endl;

    if (near_dist < _reach_distance) {
        m_waypoints.pop_front();
        m_waypointsChanged(m_waypoints);
        if (m_waypoints.empty()) {
            m_goalReached = true;
            // m_twistChangedCallback(0, 0);
            setTwist(0, 0);
        }
        return;
    }

    double target_angle = std::atan2(dy, dx);
    double angle_error = angleDistance(m_pos.yaw, target_angle);

    double lin_vel = _kp_lin * near_dist;
    for (auto &waypoint : m_waypoints) {
        lin_vel += _kp_lin * near_dist;
        if (lin_vel > _max_lin_vel) {
            lin_vel = _max_lin_vel;
            break;
        }
    }
    double max_angle_error = 20.0 / 180.0 * M_PI;
    lin_vel *= 1.0 - std::clamp(std::abs(angle_error) / max_angle_error, 0.0, 1.0);

    // double lin_vel = std::min(_kp_lin * distance, _max_lin_vel);
    double ang_vel = std::clamp(_kp_ang * angle_error, -_max_ang_vel, _max_ang_vel);

    // if (std::abs(angle_error) > 60.0 / 180.0 * M_PI) {
    //     lin_vel = 0.0;
    // }

    // m_twistChangedCallback(lin_vel, ang_vel);
    setTwist(lin_vel, ang_vel);
}

void Navigator::loockhead() {
    double loockhead = _loockhead;
    while (loockhead >= _reach_distance && !m_waypoints.empty()) {
        VecF pos = {m_pos.x, m_pos.y};
        VecF front = {m_waypoints.front().x, m_waypoints.front().y};
        // ищем пересечение loockhead линии от текущей позиции до первой точки
        double frontDistSq = pos.distSq(front);
        if (frontDistSq >= loockhead * loockhead) {
            VecF X = pos + (front - pos) * sqrt(loockhead * loockhead / frontDistSq);
            if (!lineBlocked(pos, X)) {
                m_waypoints[0].x = X.x;
                m_waypoints[0].y = X.y;
                return;
            }
        }
        // ищем пересечение loockhead с отрезком пути
        for (size_t i = 1; i < m_waypoints.size(); ++i) {
            VecF X(NAN, NAN);
            lineIntersectsCircle({m_waypoints[i-1].x, m_waypoints[i-1].y}, {m_waypoints[i].x, m_waypoints[i].y}, pos, loockhead, &X);
            if (!std::isnan(X.x) && !lineBlocked(pos, X)) {
                m_waypoints.erase(m_waypoints.begin(), m_waypoints.begin() + i-1);
                m_waypoints[0].x = X.x;
                m_waypoints[0].y = X.y;
                return;
            }
        }
        loockhead *= 0.8;
    }
}
