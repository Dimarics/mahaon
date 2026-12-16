#ifndef NAVIGATOR_H
#define NAVIGATOR_H

#include <deque>
#include <functional>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <nav_msgs/msg/occupancy_grid.hpp>
#include <chrono>
#include <mahaon/vec.h>

class Navigator
{
public:
    struct Position {
        double x;
        double y;
        double yaw;
    };
    Navigator();
    void setWaypoint(double x, double y);
    void addWaypoint(double x, double y);
    // void addWaypoints(const std::vector<Position> &waypoints);
    void clearWaypoints();
    void updatePos(double x, double y, double yaw);
    void updateObstacles(const sensor_msgs::msg::LaserScan::SharedPtr &laser_scan);
    void updateMap(const nav_msgs::msg::OccupancyGrid::SharedPtr &map);
    void setTwist(double lin_vel, double ang_vel);
    void setTwistPersent(double lin_vel, double ang_vel);

    inline void setPlanning(bool planning) { m_planning = planning; }

    inline bool goalReached() { return m_goalReached; }
    // inline void onTwistChanged(const std::function<void (double, double)> &callback) {
    //     m_twistChangedCallback = callback;
    // }
    inline void onPwmChanged(const std::function<void (int32_t, int32_t)> &callback) {
        m_pwmChangedCallback = callback;
    }
    inline void onWaypointsChanged(const std::function<void (const std::deque<Position>&)> &callback) {
        m_waypointsChanged = callback;
    }
    inline void onPlanUpdateRequest(const std::function<void (const Position &goal)> &callback) {
        m_planUpdateRequest = callback;
    }

private:
    double _robot_radius;
    double _wheel_base;
    double _wheel_d;
    double _max_lin_vel;
    double _max_ang_vel;
    double _lin_accel;
    double _ang_accel;
    double _k_pwm;
    double _influence_r;
    double _safe_distance;
    double _cost_scaling_factor;
    double _obs_dir_weight;
    double _reach_distance;
    double _kp_lin;
    double _kp_ang;
    double _max_angle_error;
    double _loockhead;

    bool m_goalReached;
    bool m_planning;
    Position m_pos;
    // Position m_targetPos;
    std::deque<Position> m_waypoints;
    std::vector<VecF> m_mapObstacles;
    sensor_msgs::msg::LaserScan::SharedPtr m_laserScan;
    // std::function<void (double, double)> m_twistChangedCallback;
    std::chrono::steady_clock::time_point m_timestamp;

    std::function<void (int32_t, int32_t)> m_pwmChangedCallback;
    std::function<void (const std::deque<Position>&)> m_waypointsChanged;
    std::function<void (const Position &goal)> m_planUpdateRequest;

    double angleDistance(double from, double to);
    bool lineIntersectsCircle(const VecF &A, const VecF &B, const VecF &O, double R, VecF *X = nullptr);
    bool lineBlocked(const VecF& from, const VecF& to);
    bool pathBlocked();
    void moveToPoint();
    void loockhead();
};

#endif // NAVIGATOR_H
