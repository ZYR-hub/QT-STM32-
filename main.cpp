#include "dialog.h"
#include "splashvideo.h"  // 添加开机视频头文件
#include <QApplication>
#include <QLoggingCategory>
#include <QFile>
#include <QDir>
#include <QTimer>
#include <QMediaPlayer>  // 添加这个头文件

#ifdef _WIN32
#include <crtdbg.h>  // Windows特有的内存泄漏检测
#endif

int main(int argc, char *argv[])
{
    qDebug() << "=== APPLICATION START ===";

    // 创建应用程序对象
    QApplication a(argc, argv);

    // 设置应用程序信息
    a.setApplicationName("AI Login System");
    a.setOrganizationName("MyCompany");
    a.setApplicationVersion("2.0");

    // ===== 关键修改：防止应用在没有窗口时退出 =====
    a.setQuitOnLastWindowClosed(false);  // 添加这一行
    // 设置应用程序元数据
    a.setApplicationName("AI_Login_System");
    a.setOrganizationName("MyCompany");
    a.setOrganizationDomain("example.com");

    // Windows平台启用内存泄漏检测
    #ifdef _WIN32
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
    #endif

    // ===== 注释掉可能导致问题的退出处理代码 =====
    /*
    // 连接应用程序退出信号
    QObject::connect(&a, &QApplication::aboutToQuit, []() {
        qDebug() << "Application about to quit, cleaning up resources...";

        // 确保所有窗口关闭
        QApplication::closeAllWindows();

        // 等待所有事件处理完成
        QApplication::processEvents();

        qDebug() << "Cleanup completed";
    });
    */

    // 检查媒体支持
    QStringList supportedFormats = QMediaPlayer::supportedMimeTypes();
    qDebug() << "Supported media formats:" << supportedFormats;

    // ========== 添加开机视频播放 ==========
    SplashVideo splashVideo;
    splashVideo.setWindowTitle("AI Login System - Starting...");
    splashVideo.setSkipEnabled(true);

    // 视频文件路径 - 使用绝对路径
    QString videoPath = "D:/sbqt/C++ceshi/AImenshuo/dongfangNCOP.mp4";

    // 检查文件是否存在
    if (QFile::exists(videoPath)) {
        qDebug() << "Video file exists at:" << videoPath;
    } else {
        qDebug() << "Video file NOT found at:" << videoPath;
        // 尝试项目目录
        videoPath = "dongfangNCOP.mp4";
        if (!QFile::exists(videoPath)) {
            qDebug() << "Video file NOT found in project directory";
            // 使用相对路径
            videoPath = "./dongfangNCOP.mp4";
        }
    }

    // 播放视频
    splashVideo.playVideo(videoPath);
    splashVideo.show();

    // 创建主窗口，但不立即显示
    Dialog w;
    w.hide();  // 初始隐藏，等待视频播放完成后显示

    // 连接信号：当视频播放完成时显示主窗口
    QObject::connect(&splashVideo, &SplashVideo::videoFinished,
                     [&]() {
                         qDebug() << "Startup video finished, showing main window";
                         splashVideo.close();

                         // 立即显示主窗口，不延迟
                         w.show();
                         w.raise();
                         w.activateWindow();

                         qDebug() << "Main window shown";

                         // 设置主窗口为活动窗口
                         QApplication::setActiveWindow(&w);

                         // 确保应用程序知道有窗口
                         QApplication::processEvents();
                     });

    // 连接信号：当用户跳过视频时显示主窗口
    QObject::connect(&splashVideo, &SplashVideo::videoSkipped,
                     [&]() {
                         qDebug() << "Startup video skipped, showing main window";
                         splashVideo.close();
                         w.show();

                         // ===== 这里是新增的关键代码 =====
                         qDebug() << "Main window shown (skipped)";
                         // 设置应用程序的主动窗口
                         QApplication::setActiveWindow(&w);
                         // ==============================
                     });

    // 设置超时：如果视频加载或播放有问题，10秒后强制显示主窗口
    QTimer::singleShot(10000, [&]() {
        if (!w.isVisible()) {
            qDebug() << "Splash screen timeout (10s), forcing to show main window";
            splashVideo.close();
            w.show();

            // ===== 这里是新增的关键代码 =====
            qDebug() << "Main window shown (timeout)";
            // 设置应用程序的主动窗口
            QApplication::setActiveWindow(&w);
            // ==============================
        }
    });

    qDebug() << "Starting application event loop";

    // 启动事件循环前，确保主窗口是活动的
    if (w.isVisible()) {
        QApplication::setActiveWindow(&w);
    }
    qDebug() << "=== APPLICATION EXIT ===";
        return a.exec();
    }
