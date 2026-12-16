#include "mahaon/gps.h"
// #include <iostream>

GPS::GPS(boost::asio::io_context &io_context, const std::string &device)
    : m_serialPort(io_context, device)
    , m_positionChanged([](double, double){})
{
    m_serialPort.onDataReceived([this](const std::vector<uint8_t> &data) {
        // std::cout << std::string(data.begin(), data.end()) << std::endl;
        for (const uint8_t &c : data) {
            if (m_parser.encode(c)) {
                if (m_parser.satellites.isValid()) {
                    // std::cout << "[GPS] sattelites: " << m_parser.satellites.value() << std::endl;
                    m_satellitesChanged(m_parser.satellites.value());
                } else {
                    m_satellitesChanged(m_parser.satellites.value());
                }
                if (m_parser.location.isValid()) {
                    double latitude = m_parser.location.lat();
                    double longitude = m_parser.location.lng();
                    // std::cout << "[GPS] latitude: " << latitude << " | longitude: " << longitude << std::endl;
                    m_positionChanged(latitude, longitude);
                }
            }
        }
    });
}

void GPS::shutdown() {
    m_serialPort.shutdown();
}
