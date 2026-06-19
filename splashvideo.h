#ifndef SPLASHVIDEO_H
#define SPLASHVIDEO_H

#include <QDialog>
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QTimer>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStyle>
#include <QApplication>

class SplashVideo : public QDialog
{
    Q_OBJECT

public:
    explicit SplashVideo(QWidget *parent = nullptr);
    ~SplashVideo();

    void playVideo(const QString &videoPath);
    void setSkipEnabled(bool enabled);

signals:
    void videoFinished();
    void videoSkipped();

private slots:
    void onVideoFinished();
    void onSkipClicked();
    void onTimeout();
    void handleMediaError();  // 添加错误处理槽函数

private:
    void setupUI();

    QMediaPlayer *mediaPlayer;
    QVideoWidget *videoWidget;
    QPushButton *skipButton;
    QLabel *infoLabel;
    QTimer *autoCloseTimer;
    bool skipEnabled;
    bool isPlaying;
};

#endif // SPLASHVIDEO_H
