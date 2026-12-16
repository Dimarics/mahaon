#ifndef WEBSOCKETINTERFACE_H
#define WEBSOCKETINTERFACE_H

#include "qpolygon.h"
#include <QtQmlIntegration>
#include <QWebSocket>
#include <QTimer>

class WebSocketInterface : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)

public:
    enum MSG_ID : uint8_t {
        MSG_ID_COMMAND_ACCEPTED = 1,

        MSG_ID_YAW_CHANGED,
        MSG_ID_LOCAL_POSITION_CHANGED,
        MSG_ID_GLOBAL_POSITION_CHANGED,
        MSG_ID_SCAN_RECEIVED,
        MSG_ID_VELOCITIES_CHANGED,

        MSG_ID_SET_MOVE_PARAMS,
        MSG_ID_SET_MOTOR_PWM,
        MSG_ID_SET_MOTOR_SPEEDS,
        MSG_ID_SET_SPEEDS,
        MSG_ID_SET_WAYPOINT,
        MSG_ID_ADD_WAYPOINT,
        MSG_ID_SET_WAYPOINTS,
        MSG_ID_CLEAR_WAYPOINTS,
        MSG_ID_WAYPOINTS_UPDATED,

        MSG_ID_AUTOPILOT_ENABLE,
        MSG_ID_AUTOPILOT_DISABLE,
        MSG_ID_START_BUILDING_MAP,
        MSG_ID_FINISH_BUILDING_MAP,
        MSG_ID_SAVE_MAP,
        MSG_ID_CLEAR_MAP,
        MSG_ID_MAP_UPDATED,
        MSG_ID_MOWING_ENABLE,
        MSG_ID_MOWING_DISABLE,
        MSG_ID_SET_PLANNING,
        MSG_ID_SET_CAMERA_PROPERTY,

        // debug
        MSG_ID_ENC_CHANGED,
        MSG_ID_IMU_CHANGED,
        MSG_ID_LIDAR_COVARIANCE_CHANGED,
        MSG_ID_GPS_SATELLITES,
        MSG_ID_SET_IMU_WEIGHT
    };
    WebSocketInterface(QObject *parent = nullptr);
    inline bool connected() const { return m_connected; }
    Q_INVOKABLE inline bool areaContainsPoint(const QPointF &pos, const QList<QPointF> &coords) {
        return QPolygonF(coords).containsPoint(pos, Qt::OddEvenFill);
    }

private:
    bool m_connected;
    QWebSocket *m_webSocket;
    QTimer *m_connectTimer;
    QTimer *m_timeout;
    void sendMessage(const QByteArray &msg);

public slots:
    Q_INVOKABLE void connectDevice();
    Q_INVOKABLE void disconnectDevice();
    Q_INVOKABLE void setMoveParams(uint16_t stick_1_x, uint16_t stick_1_y, uint16_t stick_2_x, uint16_t stick_2_y);
    Q_INVOKABLE void setMotorPwm(uint16_t left_motor_pwm, uint16_t right_motor_pwm);
    Q_INVOKABLE void setSpeeds(float lin_vel, float ang_vel);
    Q_INVOKABLE void setWaypoint(float x, float y, float yaw, bool relative = false);
    Q_INVOKABLE void addWaypoint(float x, float y, float yaw, bool relative = false);
    Q_INVOKABLE void clearWaypoints();

    Q_INVOKABLE void startBuildingMap();
    Q_INVOKABLE void finishBuildingMap();
    Q_INVOKABLE void saveMap();
    Q_INVOKABLE void clearMap();
    Q_INVOKABLE void setMowingEnabled(bool enable);
    Q_INVOKABLE void setPlanning(bool enable);
    Q_INVOKABLE void setCameraProperty(uint8_t id, uint8_t property, const QVariant &value);

    Q_INVOKABLE void setImuWeight(float weight);

private slots:
    void messageHandler(const QByteArray &msg);

signals:
    void connectedChanged();
    void requestToSend();
    void messageAccepted();
    void yawChanged(float yaw);
    void localPositionChanged(float x, float y, float yaw);
    void globalPositionChanged(float latitude, float longitude, uint16_t altitude);
    void scanReceived(const QList<QPointF> &pointCloud);
    void velocitiesChanged(float vx, float vy, float v_yaw);
    void mapUpdated(uint32_t width, uint32_t height, float resolution,
                    double ox, double oy, const QByteArray &cells_data);
    void waypointsUpdated(const QList<QPointF> &waypoints);
    void satellitesChanged(uint8_t sattelites);
    void encPositionChanged(double x, double y, double yaw);
    void imuPositionChanged(double x, double y, double yaw);
    void lidarCovarianceChanged(float a, float b, float phi);
};

#endif // WEBSOCKETINTERFACE_H
