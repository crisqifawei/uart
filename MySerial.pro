#-------------------------------------------------
#
# Project created by QtCreator 2022-01-20T22:04:57
#
#-------------------------------------------------

QT       += core gui serialport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11
TARGET = UartDebugAssistant
TEMPLATE = app

# Windows 特有配置
win32 {
    LIBS += -ldwmapi
    RC_FILE = logo.rc
}

# Linux 特有配置
unix:!macx {
    # 如需 Linux 特有库可在此添加
}


SOURCES += main.cpp\
    user_interaction.cpp \
    uart_setting.cpp \
    uart_core.cpp \
    uart_read_work.cpp \
    custom_send_panel.cpp \
    waveform_panel.cpp

HEADERS  += \
    uart_core.h \
    uart_setting.h \
    uart_interaction.h \
    uart_read_work.h \
    uart_ring_buffer.h \
    custom_send_panel.h \
    waveform_panel.h

FORMS    += \
    uart_interface.ui \
    uart_setting.ui

TRANSLATIONS += \
    MySerial_zh_CN.ts

DISTFILES += \
        MySerial_zh_CN.qm

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    res.qrc
