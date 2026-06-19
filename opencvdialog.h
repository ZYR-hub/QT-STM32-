// opencvdialog.h
#ifndef OPENCVDIALOG_H
#define OPENCVDIALOG_H

#include <QDialog>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QMessageBox>
#include <QFileDialog>
#include <QDebug>
#include <QProgressBar>
#include <QComboBox>
#include <QGroupBox>
#include <QListWidget>
#include <QScrollArea>
#include <QScrollBar>

// OpenCV头文件
#include <opencv2/opencv.hpp>
#include <opencv2/face.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/objdetect.hpp>
#include <opencv2/video/tracking.hpp>

using namespace cv;
using namespace cv::face;
using namespace std;

class OpenCvDialog : public QDialog
{
    Q_OBJECT

public:
    explicit OpenCvDialog(const QString &username, QWidget *parent = nullptr);
    ~OpenCvDialog();

    enum Mode {
        RECOGNITION_MODE,    // 人脸识别模式
        REGISTRATION_MODE    // 人脸注册模式
    };

    enum Expression {
        EXPRESSION_NEUTRAL,      // 中性表情
        EXPRESSION_SMILE,        // 微笑
        EXPRESSION_EYE_BLINK,    // 眨眼
        EXPRESSION_HEAD_LEFT,    // 头向左
        EXPRESSION_HEAD_RIGHT,   // 头向右
        EXPRESSION_TOTAL         // 表情总数
    };

    bool isUserRegistered(const QString &username);
    int getUserLabel(const QString& username);  // 添加这行

private:
    // UI组件
    QLabel *titleLabel;
    QLabel *videoLabel;
    QPushButton *captureBtn;
    QPushButton *registerBtn;
    QPushButton *recognizeBtn;
    QPushButton *backBtn;
    QPushButton *saveBtn;
    QPushButton *loadBtn;
    QLabel *statusLabel;
    QProgressBar *progressBar;
    QLabel *expressionLabel;
    QLabel *instructionLabel;
    QGroupBox *multiFaceGroup;
    QListWidget *faceListWidget;
    QLabel *livenessLabel;
    QComboBox *livenessCombo;
    QPushButton *startLivenessBtn;

    // 标签映射
    std::map<int, QString> labelToUsernameMap;  // 标签 -> 用户名
    std::map<QString, int> usernameToLabelMap;  // 用户名 -> 标签
    int currentLabel;  // 当前用户的标签
    int labelCounter;

    // 保存映射到文件
    void saveLabelMapping();
    void loadLabelMapping();

    // 映射管理函数
    int assignLabelToUser(const QString &username);  // 添加这行声明
    void updateLabelMapping();  // 添加这行声明

    void performFaceRecognition();

    // 新增：活体检测状态
    struct LivenessState {
        bool isBlinking = false;
        bool isSmiling = false;
        bool isHeadMoving = false;
        int blinkCount = 0;
        int smileCount = 0;
        int headMoveCount = 0;
        Point2f prevFaceCenter;
        vector<Point2f> eyePoints;
        clock_t lastBlinkTime = 0;
    };

    // 新增：多脸信息
    struct FaceInfo {
        int id;
        Rect faceRect;
        string userName;
        double confidence;
        LivenessState liveness;
        bool isRegistered;
        Expression currentExpression;
        int samplesCollected;
    };

    // 是否已训练
    bool isTrained;
    bool isProcessing;

    // OpenCV组件
    cv::VideoCapture *videoCapture;
    QTimer *timer;
    QTimer *livenessTimer;
    QTimer *debugTimer;
    cv::CascadeClassifier faceCascade;
    cv::CascadeClassifier eyeCascade;
    cv::CascadeClassifier smileCascade;
    cv::Ptr<cv::face::LBPHFaceRecognizer> faceRecognizer;

    // 新增：Kalman滤波器用于头部运动跟踪
    vector<KalmanFilter> kalmanFilters;

    // 数据
    QString currentUsername;
    Mode currentMode;
    vector<cv::Mat> trainingImages;
    vector<int> trainingLabels;

    // 新增：多脸数据
    vector<FaceInfo> detectedFaces;
    map<int, vector<Mat>> faceSamples; // 按人脸ID存储样本
    map<int, vector<Expression>> faceExpressions; // 按人脸ID存储已采集的表情

    // 表情提示语
    map<Expression, QString> expressionPrompts = {
        {EXPRESSION_NEUTRAL, "Neutral Expression"},
        {EXPRESSION_SMILE, "Smile"},
        {EXPRESSION_EYE_BLINK, "Blink"},
        {EXPRESSION_HEAD_LEFT, "Turn Head Left"},
        {EXPRESSION_HEAD_RIGHT, "Turn Head Right"}
    };

    // 活体检测类型
    enum LivenessType {
        LIVENESS_NONE = 0,
        LIVENESS_BLINK = 1,
        LIVENESS_HEAD_MOVE = 2,
        LIVENESS_SMILE = 4,
        LIVENESS_ALL = 7
    };

    int currentLivenessType = LIVENESS_NONE;
    bool isLivenessTesting = false;

    // 文件路径
    QString modelFilePath;
    QString trainingDataPath;

    // 初始化函数
    void setupUI();
    void setupOpenCV();
    void loadTrainingData();
    void saveTrainingData();
    void createDebugCamera();
    void resetCamera();

    // 新增：多人脸处理函数
    vector<Rect> detectMultipleFaces(Mat &frame);
    void trackFaceMovement(FaceInfo &face, Mat &frame);
    bool detectBlink(FaceInfo &face, Mat &grayFrame);
    bool detectSmile(FaceInfo &face, Mat &grayFrame);
    bool detectHeadMovement(FaceInfo &face);
    void updateFaceList();
    void captureExpressionSample(FaceInfo &face, Expression expression, Mat &faceROI);

    // 人脸处理函数
    cv::Mat detectAndCropFace(cv::Mat &frame);
    void trainRecognizer();

    // 新增：活体检测函数
    void startLivenessTest();
    void checkLiveness(FaceInfo &face, Mat &frame);
    bool verifyLiveness(FaceInfo &face);

    // 在 opencvdialog.h 的 private 部分添加：
    void simulateCaptureInDebugMode();

    // 新增：更新按钮状态
    void updateModeButtons();

private slots:
    void updateFrame();
    void onCaptureClicked();
    void onRegisterClicked();
    void onRecognizeClicked();
    void onBackClicked();
    void onSaveClicked();
    void onLoadClicked();
    void switchMode(Mode mode);
    void onStartLivenessTest();
    void updateLivenessStatus();

signals:
    void backToMain();
    void faceRecognizedSuccess(const QString &username);
};

#endif // OPENCVDIALOG_H
