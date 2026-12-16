#ifndef MAHAON_GPS_H
#define MAHAON_GPS_H

#include "serialport.h"
#include "TinyGPS++.h"
#include <boost/asio/io_context.hpp>

class GPS
{
public:
    GPS(boost::asio::io_context &io_context, const std::string &device);
    void shutdown();
    inline void onSatellitesChanged(const std::function<void (uint8_t)> &callback) {
        m_satellitesChanged = callback;
    }
    inline void onPositionChanged(const std::function<void (double, double)> &callback) {
        m_positionChanged = callback;
    }

private:
    TinyGPSPlus m_parser;
    SerialPort m_serialPort;
    std::function<void (double, double)> m_positionChanged;
    std::function<void (uint8_t)> m_satellitesChanged;
};

#endif // MAHAON_GPS_H
