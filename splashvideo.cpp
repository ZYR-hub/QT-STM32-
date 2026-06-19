#include "splashvideo.h"
#include <QFile>
#include <QDebug>
#include <QMovie>
#include <QPainter>
#include <QDir>
#include <QScreen>

SplashVideo::SplashVideo(QWidget *parent)
    : QDialog(parent),
      mediaPlayer(nullptr),
      videoWidget(nullptr),
      skipButton(nullptr),
      infoLabel(nullptr),
      autoCloseTimer(nullptr),
      skipEnabled(true),
      isPlaying(false)
{
    // 设置无边框窗口
    this->setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    this->setAttribute(Qt::WA_TranslucentBackground);
    this->setStyleSheet("background-color: black;");

    // 获取屏幕尺寸
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();

    // 设置为中等大小窗口
    int width = 800;
    int height = 450;  // 16:9 比例

    this->resize(width, height);

    // 窗口居中
    int x = (screenGeometry.width() - width) / 2;
    int y = (screenGeometry.height() - height) / 2;
    this->move(x, y);

    // 创建UI
    setupUI();
}

SplashVideo::~SplashVideo()
{
    if (mediaPlayer) {
        mediaPlayer->stop();
        delete mediaPlayer;
    }

    if (autoCloseTimer) {
        autoCloseTimer->stop();
        delete autoCloseTimer;
    }
}

void SplashVideo::setupUI()
{
    // 创建主布局
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 创建视频播放器
    mediaPlayer = new QMediaPlayer(this);
    videoWidget = new QVideoWidget(this);

    // 设置视频输出
    mediaPlayer->setVideoOutput(videoWidget);
    videoWidget->setStyleSheet("background-color: black;");
    videoWidget->setAspectRatioMode(Qt::KeepAspectRatio);

    mainLayout->addWidget(videoWidget, 1);

    // 创建底部控制栏
    QWidget *controlWidget = new QWidget(this);
    controlWidget->setObjectName("controlWidget");
    QHBoxLayout *controlLayout = new QHBoxLayout(controlWidget);
    controlLayout->setContentsMargins(10, 5, 10, 10);
    controlLayout->setSpacing(10);

    // 信息标签
    infoLabel = new QLabel("正在加载，请稍候...", controlWidget);
    infoLabel->setStyleSheet(
        "QLabel {"
        "    color: white;"
        "    font-size: 12px;"
        "    background-color: transparent;"
        "}"
    );

    // 跳过按钮
    skipButton = new QPushButton("跳过", controlWidget);
    skipButton->setMinimumSize(60, 25);
    skipButton->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(52, 152, 219, 150);"
        "    color: white;"
        "    border: 1px solid rgba(255, 255, 255, 100);"
        "    border-radius: 3px;"
        "    font-size: 11px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(41, 128, 185, 180);"
        "}"
        "QPushButton:pressed {"
        "    background-color: rgba(33, 97, 140, 200);"
        "}"
    );

    controlLayout->addWidget(infoLabel);
    controlLayout->addStretch();
    controlLayout->addWidget(skipButton);

    mainLayout->addWidget(controlWidget);

    // 设置控制栏样式
    controlWidget->setStyleSheet(
        "#controlWidget {"
        "    background-color: rgba(0, 0, 0, 120);"
        "    border-top: 1px solid rgba(255, 255, 255, 50);"
        "}"
    );

    // 连接信号槽
    connect(skipButton, &QPushButton::clicked, this, &SplashVideo::onSkipClicked);

    // 连接媒体状态变化 - 使用更兼容的方式
    connect(mediaPlayer, &QMediaPlayer::mediaStatusChanged, this, [=](QMediaPlayer::MediaStatus status) {
        qDebug() << "Media status changed to:" << status;
        if (status == QMediaPlayer::LoadedMedia) {
            infoLabel->setText("视频加载成功，开始播放...");
        } else if (status == QMediaPlayer::BufferedMedia) {
            infoLabel->setText("正在播放...");
        } else if (status == QMediaPlayer::EndOfMedia) {
            qDebug() << "Video finished playing";
            onVideoFinished();
        } else if (status == QMediaPlayer::InvalidMedia) {
            qDebug() << "Invalid media";
            infoLabel->setText("视频格式不支持，正在跳过...");
            autoCloseTimer->start(1000);
        }
    });

    // 连接错误信号 - 使用静态转换的lambda
    connect(mediaPlayer, static_cast<void(QMediaPlayer::*)(QMediaPlayer::Error)>(&QMediaPlayer::error),
            this, [=](QMediaPlayer::Error error) {
                Q_UNUSED(error);
                qDebug() << "Media player error:" << mediaPlayer->errorString();
                infoLabel->setText("视频播放错误，正在跳过...");
                autoCloseTimer->start(1000);
            });

    // 连接状态变化
    connect(mediaPlayer, &QMediaPlayer::stateChanged, this, [=](QMediaPlayer::State state) {
        qDebug() << "Media player state changed to:" << state;
    });

    // 创建自动关闭计时器
    autoCloseTimer = new QTimer(this);
    autoCloseTimer->setSingleShot(true);
    connect(autoCloseTimer, &QTimer::timeout, this, &SplashVideo::onTimeout);
}

void SplashVideo::playVideo(const QString &videoPath)
{
    QFile videoFile(videoPath);

    if (!videoFile.exists()) {
        qDebug() << "Video file not found:" << videoPath;

        // 尝试其他可能的路径
        QStringList possiblePaths;
        possiblePaths << "D:/sbqt/C++ceshi/AImenshuo/dongfangNCOP.mp4"
                     << "D:/sbqt/C++ceshi/chundaima/dongfangNCOP.mp4"
                     << "dongfangNCOP.mp4"
                     << "../dongfangNCOP.mp4"
                     << "../../dongfangNCOP.mp4";

        bool found = false;
        for (const QString &path : possiblePaths) {
            if (QFile::exists(path)) {
                qDebug() << "Found video at:" << path;
                mediaPlayer->setMedia(QUrl::fromLocalFile(path));
                found = true;
                break;
            }
        }

        if (!found) {
            infoLabel->setText("未找到视频文件，正在跳过...");
            autoCloseTimer->start(1000);
            return;
        }
    } else {
        mediaPlayer->setMedia(QUrl::fromLocalFile(videoPath));
        qDebug() << "Video file found and set:" << videoPath;
    }

    // 设置音量
    mediaPlayer->setVolume(100);

    // 开始播放
    mediaPlayer->play();
    isPlaying = true;

    // 设置超时（如果视频无法播放）
    autoCloseTimer->start(10000);  // 10秒超时
}

void SplashVideo::setSkipEnabled(bool enabled)
{
    skipEnabled = enabled;
    skipButton->setVisible(enabled);
}

void SplashVideo::onVideoFinished()
{
    qDebug() << "Video finished playing";
    isPlaying = false;

    if (mediaPlayer) {
        mediaPlayer->stop();
    }

    emit videoFinished();
    this->close();
}

void SplashVideo::onSkipClicked()
{
    qDebug() << "Video skipped by user";
    isPlaying = false;

    if (mediaPlayer && mediaPlayer->state() == QMediaPlayer::PlayingState) {
        mediaPlayer->stop();
    }

    emit videoSkipped();
    this->close();
}

void SplashVideo::onTimeout()
{
    qDebug() << "Splash video timeout, closing...";
    onSkipClicked();
}

// 如果使用SIGNAL/SLOT方式，需要这个槽函数
void SplashVideo::handleMediaError()
{
    qDebug() << "Media player error (via SIGNAL/SLOT):" << mediaPlayer->errorString();
    infoLabel->setText("视频播放错误，正在跳过...");
    autoCloseTimer->start(1000);
}
