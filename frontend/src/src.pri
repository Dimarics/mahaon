include(Components/Components.pri)

INCLUDEPATH += $$PWD
QML_IMPORT_PATH += $$PWD

HEADERS += \
    $$PWD/appglobal.h \
    $$PWD/hidcontroller.h \
    $$PWD/lidarmap.h \
    $$PWD/lidarviewer.h \
    $$PWD/qbytearray_datastream.h \
    $$PWD/serialportinterface.h \
    $$PWD/streamviewer.h \
    $$PWD/websocketinterface.h

SOURCES += \
    $$PWD/appglobal.cpp \
    $$PWD/hidcontroller.cpp \
    $$PWD/lidarmap.cpp \
    $$PWD/lidarviewer.cpp \
    $$PWD/main.cpp \
    $$PWD/serialportinterface.cpp \
    $$PWD/streamviewer.cpp \
    $$PWD/websocketinterface.cpp

resources.files += \
    $$PWD/main.qml \
    $$PWD/CameraViewer.qml \
    $$PWD/Device.qml \
    $$PWD/LidarMapViewer.qml \
    $$PWD/MapViewer.qml
