QT += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++20

SOURCES += \
    main.cpp \
    videocapture.cpp \
    webserver.cpp \
    webserversession.cpp

HEADERS += \
    mahaon/buf_datastream.h \
    mahaon/videocapture.h \
    mahaon/webserver.h \
    mahaon/webserversession.h \
    mainwindow.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

INCLUDEPATH += D:/Programs/lib/boost_1_91_0
LIBS += -lntdll -lshell32 -ladvapi32 -luser32 -lws2_32 -lbcrypt -lmswsock -lwsock32
LIBS += -LD:/Programs/lib/boost_1_91_0/stage/lib

INCLUDEPATH += D:/Programs/lib/OpenCV-4.12.0/include
LIBS += -LD:/Programs/lib/OpenCV-4.12.0/bin
LIBS += -lopencv_core4120
LIBS += -lopencv_highgui4120
LIBS += -lopencv_imgcodecs4120
LIBS += -lopencv_imgproc4120
LIBS += -lopencv_video4120
LIBS += -lopencv_videoio4120
LIBS += -lopencv_objdetect4120
LIBS += -lopencv_calib3d4120
LIBS += -lopencv_features2d4120
LIBS += -lopencv_dnn4120
