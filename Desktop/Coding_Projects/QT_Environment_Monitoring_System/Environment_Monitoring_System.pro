#-------------------------------------------------
#
# Project created by QtCreator 2025-09-07T15:24:07
#
#-------------------------------------------------

QT       += core gui
QT += widgets serialport charts #for chartwidget
CONFIG += resources_big #开启大资源，允许加入更多资源图标

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = Environment_Monitoring_System
TEMPLATE = app

#DEFINES += CONFIG_INI_PATH=\\\"$${PWD}/bin/config.ini\\\" # 把ini文件的固定路径编进可执行文件
DEFINES += CONFIG_INI_PATH=\\\"./config.ini\\\"
#DEFINES += CONFIG_VIDEO_PATH=\\\"$${PWD}/bin/videos\\\" # 作为监控的默认保存路径，如果没有ini，新建的时候也会用这个当默认路径
DEFINES += CONFIG_VIDEO_PATH=\\\"./videos\\\"

# -------------------- 额外添加了这些代码来引进ffmpeg --------------------
INCLUDEPATH += $$PWD/ffmpeglib/include

DESTDIR = bin

LIBS += $$PWD/ffmpeglib/lib/avcodec.lib  \
        $$PWD/ffmpeglib/lib/avdevice.lib  \
        $$PWD/ffmpeglib/lib/avfilter.lib  \
        $$PWD/ffmpeglib/lib/avformat.lib  \
        $$PWD/ffmpeglib/lib/avutil.lib  \
        $$PWD/ffmpeglib/lib/swresample.lib  \
        $$PWD/ffmpeglib/lib/swscale.lib
# -------------------- 额外添加了这些代码来引进ffmpeg --------------------

QT += multimedia multimediawidgets  #for DemoVideoTile

# 自定义添加:  ----------- SQLite3 头文件和库目录  -----------
DESTDIR = bin
INCLUDEPATH += $$PWD/lib
LIBS += $$PWD/lib/sqlite3.lib
#DEFINES += DB_PATH=\\\"$${PWD}/bin/OMO250404.db\\\"
DEFINES += DB_PATH=\\\"./OMO250404.db\\\"

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

CONFIG += c++11

SOURCES += \
        main.cpp \
    view/mainscreenwidget.cpp \
    view/setupwidget.cpp \
    view/chartwidget.cpp \
    data/QtSQLop.cpp \
    data/alarmmanager.cpp \
    view/alarmpiewidget.cpp \
    view/welcomewidget.cpp \
    tools/myitem.cpp \
    view/loginwidget.cpp \
    view/registerwidget.cpp \
    tools/encodetoh264.cpp \
    tools/camerathread.cpp \
    view/livecameratile.cpp \
    view/demovideotile.cpp \
    tools/videoviewport.cpp \
    view/playbackwidget.cpp \
    tools/playthread.cpp

HEADERS += \
    view/mainscreenwidget.h \
    view/setupwidget.h \
    view/chartwidget.h \
    data/QtSQLop.h \
    data/alarmmanager.h \
    view/alarmpiewidget.h \
    view/welcomewidget.h \
    tools/myitem.h \
    view/loginwidget.h \
    view/registerwidget.h \
    tools/encodetoh264.h \
    tools/camerathread.h \
    view/livecameratile.h \
    view/demovideotile.h \
    tools/videoviewport.h \
    view/playbackwidget.h \
    tools/playthread.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    resources.qrc
