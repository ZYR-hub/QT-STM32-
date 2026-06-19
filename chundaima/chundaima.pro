QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# 源文件和头文件
SOURCES += \
    dialog.cpp \
    main.cpp

HEADERS += \
    dialog.h

# 默认规则
DESTDIR = $$PWD/bin
OBJECTS_DIR = $$PWD/build/.obj
MOC_DIR = $$PWD/build/.moc
RCC_DIR = $$PWD/build/.rcc
UI_DIR = $$PWD/build/.ui

# 编译设置
QMAKE_CXXFLAGS += -std=c++11

# Windows 平台特定的设置
win32 {
    # 设置 Qt 库的路径（根据你的安装调整）
    QT_PATH = $$[QT_INSTALL_PREFIX]
    message("Qt installation path: $$QT_PATH")

    # 添加 Qt 库目录
    CONFIG(debug, debug|release) {
        # Debug 配置
        LIBS += -L$$QT_PATH/lib
        LIBS += -lQt5Widgetsd -lQt5Guid -lQt5Cored
        DEFINES += QT_DLL
    } else {
        # Release 配置
        LIBS += -L$$QT_PATH/lib
        LIBS += -lQt5Widgets -lQt5Gui -lQt5Core
        DEFINES += QT_DLL
    }
} else {
    # Linux/Mac 平台
    unix {
        CONFIG(debug, debug|release) {
            LIBS += -lQt5Widgets -lQt5Gui -lQt5Core
        } else {
            LIBS += -lQt5Widgets -lQt5Gui -lQt5Core
        }
    }
}

INCLUDEPATH += $$PWD/
DEPENDPATH += $$PWD/

# 目标文件
TARGET = LoginSystem
