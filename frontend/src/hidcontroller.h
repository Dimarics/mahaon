#ifndef HIDCONTROLLER_H
#define HIDCONTROLLER_H

#include <QObject>
#include <SDL.h>

class HidController : public QObject
{
    Q_OBJECT
public:
    HidController(QObject *parent = nullptr);

private:
    SDL_Joystick *m_joystick;
    void timerEvent(QTimerEvent *event);
};

#endif // HIDCONTROLLER_H
