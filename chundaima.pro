QT += core gui multimedia multimediawidgets serialport
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# 源文件和头文件
SOURCES += \
    dialog.cpp \
    main.cpp \
    opencvdialog.cpp \
    splashvideo.cpp \
    controlpanel.cpp

HEADERS += \
    dialog.h \
    opencvdialog.h \
    splashvideo.h \
    controlpanel.h

# 默认规则
DESTDIR = $$PWD/bin
OBJECTS_DIR = $$PWD/build/.obj
MOC_DIR = $$PWD/build/.moc
RCC_DIR = $$PWD/build/.rcc

# 编译设置
QMAKE_CXXFLAGS += -std=c++11

# OpenCV 包含路径 - 使用绝对路径
INCLUDEPATH += D:/opencv/opencv3.4-install/install/include
INCLUDEPATH += D:/opencv/opencv3.4-install/install/include/opencv
INCLUDEPATH += D:/opencv/opencv3.4-install/install/include/opencv2

# OpenCV 库路径和库文件 - 使用绝对路径
LIBS += D:/opencv/opencv3.4-install/install/x86/mingw/lib/libopencv_*.a

# Windows 平台设置
win32 {
    # 添加串口和其他系统库
    win32:g++|win32-g++ {
        LIBS += -lstdc++
        LIBS += -lgcc
        LIBS += -lgdi32
        LIBS += -luser32
        LIBS += -lkernel32
        LIBS += -lwinmm
        LIBS += -lcomctl32
        LIBS += -lopengl32
        LIBS += -lws2_32
    }
}

INCLUDEPATH += $$PWD/
DEPENDPATH += $$PWD/

# 目标文件
TARGET = AI_Login_System

# 项目根目录的绝对路径
PROJECT_ROOT = D:/sbqt/C++ceshi/AImenshuo

# 构建后复制 Haar Cascade 文件 - 使用绝对路径
haarcascade_source = D:/opencv/opencv3.4-install/install/etc/haarcascades/haarcascade_frontalface_default.xml
haarcascade_dest = $$OUT_PWD/haarcascade_frontalface_default.xml

# 检查源文件是否存在
haarcascade_exists = $$files($$haarcascade_source)
!isEmpty(haarcascade_exists) {
    QMAKE_POST_LINK += $$quote(cmd /c copy /Y "$$haarcascade_source" "$$haarcascade_dest")
    message("Will copy Haar cascade file from OpenCV installation to build directory")
}

# 复制到项目根目录（可选）
!isEmpty(haarcascade_exists) {
    QMAKE_POST_LINK += $$quote(cmd /c copy /Y "$$haarcascade_source" "$$PROJECT_ROOT/")
}

# 调试信息输出
message("Build configuration:")
message("Target: $$TARGET")
message("OpenCV include path: D:/opencv/opencv3.4-install/install/include")
message("OpenCV lib path: D:/opencv/opencv3.4-install/install/x86/mingw/lib")
message("Haar cascade source: $$haarcascade_source")
