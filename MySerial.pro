#-------------------------------------------------
#
# Project created by QtCreator 2022-01-20T22:04:57
#
#-------------------------------------------------

QT       += core gui serialport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

CONFIG += c++11
TARGET = UartDebugAssistant
TEMPLATE = app
VERSION = 1.0.2

# Windows 特有配置
win32 {
    LIBS += -ldwmapi
    RC_FILE = logo.rc
}

# macOS 特有配置；build_macos.sh 会在 qmake 前生成 logo.icns
macx {
    ICON = logo.icns
}

# Linux 特有配置
unix:!macx {
    target.path = /usr/local/bin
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
else: unix:!android:!macx: target.path = /usr/local/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    res.qrc
