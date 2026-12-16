#include "hidcontroller.h"
#include "qdebug.h"

HidController::HidController(QObject *parent) : QObject{parent} {
    SDL_Init(SDL_INIT_JOYSTICK);
    m_joystick = SDL_JoystickOpen(0);
    SDL_JoystickGUID guid = SDL_JoystickGetDeviceGUID(0);
    char guid_str[33];
    SDL_JoystickGetGUIDString(guid, guid_str, sizeof(guid_str));
    // qDebug() << guid_str;
    startTimer(100);
}

void HidController::timerEvent(QTimerEvent *) {
    SDL_JoystickUpdate();
    if (!SDL_JoystickGetAttached(m_joystick)) {
        m_joystick = SDL_JoystickOpen(0);
        // qDebug() << (m_joystick ? "Joystick connect" : "Joystick error");
    } else {
        // SDL_JoystickGetHat(m_joystick, 0)
        // SDL_JoystickGetAxis(m_joystick, 3)
        // qDebug() << "=======================";
        qDebug() << "axis 0:" << SDL_JoystickGetAxis(m_joystick, 0);
        qDebug() << "axis 1:" << SDL_JoystickGetAxis(m_joystick, 1);
        qDebug() << "axis 2:" << SDL_JoystickGetAxis(m_joystick, 2);
    }
}
