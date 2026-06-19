#include <QScrollArea>  // 添加这行
#include <QScrollBar>   // 添加这行
#include "opencvdialog.h"
#include <QApplication>
#include <QDir>
#include <QCoreApplication>
#include <QDateTime>
#include <QThread>
#include <QListWidgetItem>
#include <QVBoxLayout>  // 确保有这个
#include <QHBoxLayout>  // 确保有这个
OpenCvDialog::OpenCvDialog(const QString &username, QWidget *parent)
    : QDialog(parent),
      currentUsername(username),
      currentLabel(-1),  // 初始化
      currentMode(RECOGNITION_MODE),
      labelCounter(0),
      isTrained(false),
      isProcessing(false),
      videoCapture(nullptr),
      timer(nullptr),
      livenessTimer(nullptr),
      debugTimer(nullptr),
      currentLivenessType(LIVENESS_NONE),
      isLivenessTesting(false)
{
    // 设置窗口属性
    this->setWindowTitle("AI Face Recognition System - Enhanced Edition");
    this->resize(1400, 900);

    // 初始化文件路径
    modelFilePath = "face_recognizer_model.xml";
    trainingDataPath = "face_training_data/";

    // 确保训练数据目录存在
    QDir dir;
    if (!dir.exists(trainingDataPath)) {
        dir.mkpath(trainingDataPath);
    }

    loadLabelMapping();

       // 为当前用户分配标签
       currentLabel = assignLabelToUser(currentUsername);
       qDebug() << "Current user:" << currentUsername << "assigned label:" << currentLabel;

    // 设置UI
       setupUI();

       // 初始化OpenCV
       setupOpenCV();

       // 加载训练数据
       loadTrainingData();

       // 检查模型状态并设置初始模式
       if (!isTrained || trainingImages.empty()) {
           // 如果没有训练数据，自动切换到注册模式
           switchMode(REGISTRATION_MODE);
       } else {
           // 已有训练数据，保持在成功模式
           switchMode(RECOGNITION_MODE);
       }
   }
int OpenCvDialog::getUserLabel(const QString& username) {
    auto it = usernameToLabelMap.find(username);
    if (it != usernameToLabelMap.end()) {
        return it->second;
    }
    return -1; // 用户未注册
}
void OpenCvDialog::setupUI() {
    // Create main layout
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // Left video area
    QWidget *videoWidget = new QWidget(this);
    QVBoxLayout *videoLayout = new QVBoxLayout(videoWidget);
    videoLayout->setSpacing(10);

    // Title label (这部分保持不变)
    titleLabel = new QLabel("AI Face Recognition System - Enhanced Edition", this);
    QFont titleFont("Arial", 20, QFont::Bold);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(
        "QLabel {"
        "    color: #2c3e50;"
        "    background-color: #ecf0f1;"
        "    padding: 15px;"
        "    border-radius: 10px;"
        "    border: 2px solid #3498db;"
        "}"
    );
    videoLayout->addWidget(titleLabel);

    // Video display area (这部分保持不变)
    videoLabel = new QLabel(this);
    videoLabel->setMinimumSize(800, 600);
    videoLabel->setAlignment(Qt::AlignCenter);
    videoLabel->setStyleSheet(
        "QLabel {"
        "    background-color: #2c3e50;"
        "    border: 3px solid #3498db;"
        "    border-radius: 10px;"
        "}"
    );
    videoLayout->addWidget(videoLabel, 1);

    // Status label (这部分保持不变)
    statusLabel = new QLabel("Ready to start face recognition...", this);
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setFont(QFont("Arial", 12));
    statusLabel->setStyleSheet(
        "QLabel {"
        "    color: #34495e;"
        "    background-color: #ecf0f1;"
        "    padding: 10px;"
        "    border-radius: 5px;"
        "    border: 1px solid #bdc3c7;"
        "}"
    );
    videoLayout->addWidget(statusLabel);

    // Registration progress bar (这部分保持不变)
    QWidget *progressWidget = new QWidget(this);
    QHBoxLayout *progressLayout = new QHBoxLayout(progressWidget);
    progressLayout->setContentsMargins(0, 5, 0, 5);

    QLabel *progressTitle = new QLabel("Registration Progress:", this);
    progressTitle->setFont(QFont("Arial", 10));

    progressBar = new QProgressBar(this);
    progressBar->setRange(0, EXPRESSION_TOTAL * 2);
    progressBar->setValue(0);
    progressBar->setFormat("%v/%m samples");
    progressBar->setStyleSheet(
        "QProgressBar {"
        "    border: 1px solid #bdc3c7;"
        "    border-radius: 5px;"
        "    text-align: center;"
        "    height: 20px;"
        "}"
        "QProgressBar::chunk {"
        "    background-color: #2ecc71;"
        "    border-radius: 4px;"
        "}"
    );

    progressLayout->addWidget(progressTitle);
    progressLayout->addWidget(progressBar, 1);
    videoLayout->addWidget(progressWidget);

    // Expression prompt (这部分保持不变)
    expressionLabel = new QLabel("Current Expression: Neutral", this);
    expressionLabel->setFont(QFont("Arial", 11, QFont::Bold));
    expressionLabel->setStyleSheet("color: #e74c3c;");
    videoLayout->addWidget(expressionLabel);

    // Operation instruction (这部分保持不变)
    instructionLabel = new QLabel("Please make the corresponding expression as prompted, then click 'Capture'", this);
    instructionLabel->setFont(QFont("Arial", 10));
    instructionLabel->setStyleSheet("color: #7f8c8d;");
    videoLayout->addWidget(instructionLabel);

    // ========== 这里是修改的关键部分 ==========
    // Button layout
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(10);

    // Mode switch buttons
    registerBtn = new QPushButton("Register Face", this);
    registerBtn->setFont(QFont("Arial", 12, QFont::Bold));
    registerBtn->setMinimumSize(120, 40);
    registerBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #27ae60;"
        "    color: white;"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #2ecc71;"
        "}"
    );
    // 使用lambda连接信号
    connect(registerBtn, &QPushButton::clicked, this, [this]() {
        if (currentMode != REGISTRATION_MODE) {
            switchMode(REGISTRATION_MODE);
        }
    });

    recognizeBtn = new QPushButton("Recognize Face", this);
    recognizeBtn->setFont(QFont("Arial", 12, QFont::Bold));
    recognizeBtn->setMinimumSize(120, 40);
    recognizeBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #3498db;"
        "    color: white;"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #2980b9;"
        "}"
    );
    // 使用lambda连接信号，添加模型检查
    connect(recognizeBtn, &QPushButton::clicked, this, [this]() {
        if (currentMode != RECOGNITION_MODE) {
            // 检查是否有训练好的模型
            if (!isTrained) {
                QMessageBox::warning(this, "No Model",
                    "No face model trained yet. Please register faces first.");
                return;
            }
            switchMode(RECOGNITION_MODE);
        }
    });

    // Capture button - 功能按钮，根据模式变化
    captureBtn = new QPushButton("Capture Sample", this);
    captureBtn->setFont(QFont("Arial", 12, QFont::Bold));
    captureBtn->setMinimumSize(120, 40);
    // 初始样式
    captureBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #e67e22;"
        "    color: white;"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #d35400;"
        "}"
    );
    // 连接信号 - 使用现有的onCaptureClicked槽函数
    connect(captureBtn, &QPushButton::clicked, this, &OpenCvDialog::onCaptureClicked);

    // Liveness detection related (这部分保持不变)
    QWidget *livenessWidget = new QWidget(this);
    QHBoxLayout *livenessLayout = new QHBoxLayout(livenessWidget);
    livenessLayout->setSpacing(5);

    livenessLabel = new QLabel("Liveness Detection:", this);
    livenessLabel->setFont(QFont("Arial", 10));

    livenessCombo = new QComboBox(this);
    livenessCombo->addItem("No Liveness Detection", LIVENESS_NONE);
    livenessCombo->addItem("Blink Detection", LIVENESS_BLINK);
    livenessCombo->addItem("Head Movement Detection", LIVENESS_HEAD_MOVE);
    livenessCombo->addItem("Smile Detection", LIVENESS_SMILE);
    livenessCombo->addItem("Comprehensive Detection", LIVENESS_ALL);
    livenessCombo->setCurrentIndex(0);

    startLivenessBtn = new QPushButton("Start Detection", this);
    startLivenessBtn->setFont(QFont("Arial", 10));
    startLivenessBtn->setMinimumSize(80, 30);
    startLivenessBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #9b59b6;"
        "    color: white;"
        "    border-radius: 5px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #8e44ad;"
        "}"
    );
    connect(startLivenessBtn, &QPushButton::clicked, this, &OpenCvDialog::onStartLivenessTest);

    livenessLayout->addWidget(livenessLabel);
    livenessLayout->addWidget(livenessCombo);
    livenessLayout->addWidget(startLivenessBtn);

    // 将按钮添加到布局
    buttonLayout->addWidget(registerBtn);
    buttonLayout->addWidget(recognizeBtn);
    buttonLayout->addWidget(captureBtn);
    buttonLayout->addStretch();
    buttonLayout->addWidget(livenessWidget);

    videoLayout->addLayout(buttonLayout);

    // ========== 右侧信息面板 (这部分保持不变) ==========
    QWidget *infoPanel = new QWidget(this);
    infoPanel->setMinimumWidth(350);
    infoPanel->setMaximumWidth(400);
    infoPanel->setStyleSheet(
        "QWidget {"
        "    background-color: #f8f9fa;"
        "    border: 1px solid #dee2e6;"
        "    border-radius: 10px;"
        "}"
    );

    QScrollArea *scrollArea = new QScrollArea(infoPanel);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setStyleSheet(
        "QScrollArea {"
        "    border: none;"
        "    background: transparent;"
        "}"
    );

    QWidget *scrollContent = new QWidget();
    QVBoxLayout *infoLayout = new QVBoxLayout(scrollContent);
    infoLayout->setSpacing(20);
    infoLayout->setContentsMargins(20, 20, 20, 20);

    // Detected Faces Group
    multiFaceGroup = new QGroupBox("Detected Faces", scrollContent);
    multiFaceGroup->setFont(QFont("Arial", 12, QFont::Bold));
    multiFaceGroup->setStyleSheet(
        "QGroupBox {"
        "    background-color: white;"
        "    border: 1px solid #ced4da;"
        "    border-radius: 8px;"
        "    margin-top: 10px;"
        "}"
        "QGroupBox::title {"
        "    subcontrol-origin: margin;"
        "    left: 10px;"
        "    padding: 0 5px 0 5px;"
        "}"
    );
    QVBoxLayout *faceLayout = new QVBoxLayout(multiFaceGroup);
    faceLayout->setContentsMargins(10, 20, 10, 10);

    faceListWidget = new QListWidget(multiFaceGroup);
    faceListWidget->setMinimumHeight(150);
    faceListWidget->setMaximumHeight(250);
    faceListWidget->setStyleSheet(
        "QListWidget {"
        "    border: 1px solid #ced4da;"
        "    border-radius: 5px;"
        "    background-color: white;"
        "}"
        "QListWidget::item {"
        "    padding: 8px;"
        "    border-bottom: 1px solid #e9ecef;"
        "    min-height: 30px;"
        "}"
        "QListWidget::item:selected {"
        "    background-color: #e3f2fd;"
        "}"
    );
    faceLayout->addWidget(faceListWidget);
    infoLayout->addWidget(multiFaceGroup);

    // Liveness Detection Status Group
    QGroupBox *livenessGroup = new QGroupBox("Liveness Detection Status", scrollContent);
    livenessGroup->setFont(QFont("Arial", 12, QFont::Bold));
    livenessGroup->setStyleSheet(
        "QGroupBox {"
        "    background-color: white;"
        "    border: 1px solid #ced4da;"
        "    border-radius: 8px;"
        "    margin-top: 10px;"
        "}"
        "QGroupBox::title {"
        "    subcontrol-origin: margin;"
        "    left: 10px;"
        "    padding: 0 5px 0 5px;"
        "}"
    );
    QVBoxLayout *livenessStatusLayout = new QVBoxLayout(livenessGroup);
    livenessStatusLayout->setSpacing(15);
    livenessStatusLayout->setContentsMargins(15, 25, 15, 15);

    QLabel *blinkLabel = new QLabel("Blink Count: 0", livenessGroup);
    blinkLabel->setObjectName("blinkLabel");
    blinkLabel->setFont(QFont("Arial", 11));
    blinkLabel->setMinimumHeight(25);
    blinkLabel->setStyleSheet("QLabel { padding: 5px; }");

    QLabel *smileLabel = new QLabel("Smile Detection: Not Detected", livenessGroup);
    smileLabel->setObjectName("smileLabel");
    smileLabel->setFont(QFont("Arial", 11));
    smileLabel->setMinimumHeight(25);
    smileLabel->setStyleSheet("QLabel { padding: 5px; }");

    QLabel *headLabel = new QLabel("Head Movement: Stationary", livenessGroup);
    headLabel->setObjectName("headLabel");
    headLabel->setFont(QFont("Arial", 11));
    headLabel->setMinimumHeight(25);
    headLabel->setStyleSheet("QLabel { padding: 5px; }");

    livenessStatusLayout->addWidget(blinkLabel);
    livenessStatusLayout->addWidget(smileLabel);
    livenessStatusLayout->addWidget(headLabel);
    livenessStatusLayout->addStretch();

    infoLayout->addWidget(livenessGroup);

    // Data Management Group
    QGroupBox *dataGroup = new QGroupBox("Data Management", scrollContent);
    dataGroup->setFont(QFont("Arial", 12, QFont::Bold));
    dataGroup->setStyleSheet(
        "QGroupBox {"
        "    background-color: white;"
        "    border: 1px solid #ced4da;"
        "    border-radius: 8px;"
        "    margin-top: 10px;"
        "}"
        "QGroupBox::title {"
        "    subcontrol-origin: margin;"
        "    left: 10px;"
        "    padding: 0 5px 0 5px;"
        "}"
    );
    QVBoxLayout *dataLayout = new QVBoxLayout(dataGroup);
    dataLayout->setSpacing(15);
    dataLayout->setContentsMargins(15, 25, 15, 15);

    saveBtn = new QPushButton("Save Model", dataGroup);
    saveBtn->setFont(QFont("Arial", 11));
    saveBtn->setMinimumHeight(40);
    saveBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #9b59b6;"
        "    color: white;"
        "    border-radius: 6px;"
        "    padding: 8px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #8e44ad;"
        "}"
    );

    loadBtn = new QPushButton("Load Model", dataGroup);
    loadBtn->setFont(QFont("Arial", 11));
    loadBtn->setMinimumHeight(40);
    loadBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #34495e;"
        "    color: white;"
        "    border-radius: 6px;"
        "    padding: 8px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #2c3e50;"
        "}"
    );

    dataLayout->addWidget(saveBtn);
    dataLayout->addWidget(loadBtn);
    dataLayout->addStretch();

    connect(saveBtn, &QPushButton::clicked, this, &OpenCvDialog::onSaveClicked);
    connect(loadBtn, &QPushButton::clicked, this, &OpenCvDialog::onLoadClicked);

    infoLayout->addWidget(dataGroup);

    // Back button
    infoLayout->addStretch(1);

    backBtn = new QPushButton("Back to Login", scrollContent);
    backBtn->setFont(QFont("Arial", 12, QFont::Bold));
    backBtn->setMinimumHeight(50);
    backBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #e74c3c;"
        "    color: white;"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "    padding: 12px;"
        "    margin-top: 20px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #c0392b;"
        "}"
    );
    connect(backBtn, &QPushButton::clicked, this, &OpenCvDialog::onBackClicked);
    infoLayout->addWidget(backBtn);

    // 设置滚动内容
    scrollArea->setWidget(scrollContent);

    // 设置信息面板布局
    QVBoxLayout *panelLayout = new QVBoxLayout(infoPanel);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->addWidget(scrollArea);

    // 添加到主布局

    mainLayout->addWidget(videoWidget, 1);
        mainLayout->addWidget(infoPanel);
    // 初始模式设置（稍后会调用switchMode函数）
}



void OpenCvDialog::setupOpenCV() {
    try {
        resetCamera();

        QString appDir = QCoreApplication::applicationDirPath();

        // Load face detector
        QStringList cascadePaths;
        cascadePaths << "haarcascade_frontalface_default.xml"
                     << appDir + "/haarcascade_frontalface_default.xml"
                     << "D:/opencv/opencv3.4-install/install/etc/haarcascades/haarcascade_frontalface_default.xml";

        bool cascadeLoaded = false;
        for (const QString& cascadePath : cascadePaths) {
            if (faceCascade.load(cascadePath.toStdString())) {
                qDebug() << "Face detector loaded successfully:" << cascadePath;
                cascadeLoaded = true;
                break;
            }
        }

        // Load eye detector (for blink detection)
        for (const QString& cascadePath : cascadePaths) {
            QString eyePath = cascadePath;
            eyePath.replace("frontalface", "eye");
            if (eyeCascade.load(eyePath.toStdString())) {
                qDebug() << "Eye detector loaded successfully:" << eyePath;
                break;
            }
        }

        // Load smile detector
        for (const QString& cascadePath : cascadePaths) {
            QString smilePath = cascadePath;
            smilePath.replace("frontalface", "smile");
            if (smileCascade.load(smilePath.toStdString())) {
                qDebug() << "Smile detector loaded successfully:" << smilePath;
                break;
            }
        }

        if (!cascadeLoaded) {
            QMessageBox::warning(this, "Warning",
                "Face detector loading failed.\nPlease ensure haarcascade_frontalface_default.xml file exists.");
        }

        // Create face recognizer
        faceRecognizer = LBPHFaceRecognizer::create();

        // Try to open camera
        bool cameraOpened = false;
        int retryCount = 0;

        while (!cameraOpened && retryCount < 3) {
            for (int cameraIndex = 0; cameraIndex < 5; cameraIndex++) {
                videoCapture = new cv::VideoCapture(cameraIndex);

                #ifdef _WIN32
                if (!videoCapture->isOpened()) {
                    delete videoCapture;
                    videoCapture = new cv::VideoCapture(cameraIndex, cv::CAP_DSHOW);
                }
                #endif

                if (videoCapture->isOpened()) {
                    cameraOpened = true;
                    qDebug() << "Camera opened successfully, index:" << cameraIndex;

                    videoCapture->set(cv::CAP_PROP_FRAME_WIDTH, 800);
                    videoCapture->set(cv::CAP_PROP_FRAME_HEIGHT, 600);
                    videoCapture->set(cv::CAP_PROP_FPS, 30);

                    // Warm-up
                    cv::Mat warmupFrame;
                    for (int i = 0; i < 5; i++) {
                        *videoCapture >> warmupFrame;
                        QThread::msleep(30);
                    }

                    timer = new QTimer(this);
                    connect(timer, SIGNAL(timeout()), this, SLOT(updateFrame()));
                    timer->start(33); // ~30 FPS

                    statusLabel->setText(QString("Camera ready (Index: %1)").arg(cameraIndex));
                    break;
                } else {
                    delete videoCapture;
                    videoCapture = nullptr;
                    QThread::msleep(100);
                }
            }

            if (!cameraOpened) {
                retryCount++;
                if (retryCount < 3) {
                    qDebug() << "Camera not found, retrying..." << retryCount;
                    QThread::msleep(500);
                    resetCamera();
                }
            }
        }

        if (!cameraOpened) {
            qDebug() << "No camera detected, entering debug mode";
            statusLabel->setText("No camera detected, running in debug mode");
            createDebugCamera();
        }

    } catch (const cv::Exception& e) {
        QMessageBox::critical(this, "OpenCV Error",
            QString("OpenCV initialization failed: %1").arg(e.what()));
        createDebugCamera();
    }
}

// Detect multiple faces
vector<Rect> OpenCvDialog::detectMultipleFaces(Mat &frame) {
    vector<Rect> faces;
    if (frame.empty()) return faces;

    Mat gray;
    cvtColor(frame, gray, COLOR_BGR2GRAY);
    equalizeHist(gray, gray);

    // Use different parameters for multi-level detection to improve detection rate
    faceCascade.detectMultiScale(gray, faces, 1.1, 4, 0, Size(60, 60));

    return faces;
}

// Track face movement
void OpenCvDialog::trackFaceMovement(FaceInfo &face, Mat &/*frame*/) {
    if (face.faceRect.empty()) return;

    // Use Kalman filter for tracking
    if (static_cast<int>(kalmanFilters.size()) <= face.id) {
        kalmanFilters.resize(face.id + 1);

        // Initialize Kalman filter
        KalmanFilter kf(4, 2, 0);
        kf.statePre.at<float>(0) = face.faceRect.x + face.faceRect.width/2;
        kf.statePre.at<float>(1) = face.faceRect.y + face.faceRect.height/2;
        kf.statePre.at<float>(2) = 0;
        kf.statePre.at<float>(3) = 0;

        kf.transitionMatrix = (Mat_<float>(4, 4) <<
            1, 0, 1, 0,
            0, 1, 0, 1,
            0, 0, 1, 0,
            0, 0, 0, 1);

        setIdentity(kf.measurementMatrix);
        setIdentity(kf.processNoiseCov, Scalar::all(1e-4));
        setIdentity(kf.measurementNoiseCov, Scalar::all(1e-1));
        setIdentity(kf.errorCovPost, Scalar::all(1));

        kalmanFilters[face.id] = kf;
    }

    KalmanFilter &kf = kalmanFilters[face.id];

    // Prediction
    Mat prediction = kf.predict();

    // Update
    Point2f center(face.faceRect.x + face.faceRect.width/2,
                   face.faceRect.y + face.faceRect.height/2);
    Mat measurement = (Mat_<float>(2,1) << center.x, center.y);
    kf.correct(measurement);

    // Calculate speed
    float dx = center.x - face.liveness.prevFaceCenter.x;
    float dy = center.y - face.liveness.prevFaceCenter.y;
    float speed = sqrt(dx*dx + dy*dy);

    // Update movement status
    if (speed > 5.0) { // Threshold
        face.liveness.isHeadMoving = true;
        face.liveness.headMoveCount++;
    } else {
        face.liveness.isHeadMoving = false;
    }

    face.liveness.prevFaceCenter = center;
}

// Detect blinking
bool OpenCvDialog::detectBlink(FaceInfo &face, Mat &grayFrame) {
    if (face.faceRect.empty()) return false;

    // Extract eye region (upper part of face)
    Rect eyeRegion = face.faceRect;
    eyeRegion.height = face.faceRect.height * 0.4;
    eyeRegion.y += face.faceRect.height * 0.1;

    if (eyeRegion.width <= 0 || eyeRegion.height <= 0) return false;

    Mat eyeROI = grayFrame(eyeRegion);

    // Detect eyes
    vector<Rect> eyes;
    eyeCascade.detectMultiScale(eyeROI, eyes, 1.1, 2, 0, Size(20, 20));

    // Blink detection logic
    bool eyesDetected = eyes.size() >= 2;

    // If eyes were previously detected but now not detected, it might be blinking
    if (!eyesDetected && face.liveness.eyePoints.size() >= 2) {
        clock_t currentTime = clock();
        double elapsed = double(currentTime - face.liveness.lastBlinkTime) / CLOCKS_PER_SEC;

        if (elapsed > 0.5) { // Debounce, at least 0.5 seconds
            face.liveness.isBlinking = true;
            face.liveness.blinkCount++;
            face.liveness.lastBlinkTime = currentTime;

            // Update UI
            livenessTimer->start(100); // Trigger UI update
            return true;
        }
    }

    // Update eye positions
    face.liveness.eyePoints.clear();
    for (const Rect& eye : eyes) {
        face.liveness.eyePoints.push_back(Point2f(
            eye.x + eye.width/2 + eyeRegion.x,
            eye.y + eye.height/2 + eyeRegion.y
        ));
    }

    face.liveness.isBlinking = false;
    return false;
}

// Detect smile
bool OpenCvDialog::detectSmile(FaceInfo &face, Mat &grayFrame) {
    if (face.faceRect.empty()) return false;

    // Extract mouth region (lower part of face)
    Rect mouthRegion = face.faceRect;
    mouthRegion.height = face.faceRect.height * 0.3;
    mouthRegion.y += face.faceRect.height * 0.6;

    if (mouthRegion.width <= 0 || mouthRegion.height <= 0) return false;

    Mat mouthROI = grayFrame(mouthRegion);

    // Detect smile
    vector<Rect> smiles;
    smileCascade.detectMultiScale(mouthROI, smiles, 1.8, 20, 0, Size(25, 25));

    bool smiling = !smiles.empty();

    if (smiling && !face.liveness.isSmiling) {
        face.liveness.isSmiling = true;
        face.liveness.smileCount++;

        // Update UI
        livenessTimer->start(100);
        return true;
    } else if (!smiling) {
        face.liveness.isSmiling = false;
    }

    return smiling;
}

// Detect head movement
bool OpenCvDialog::detectHeadMovement(FaceInfo &face) {
    // Calculate face rectangle aspect ratio to determine head direction
    float aspectRatio = float(face.faceRect.width) / face.faceRect.height;

    // Normal frontal face aspect ratio is about 0.7-0.8
    if (aspectRatio < 0.65) { // Head tilted left
        return true;
    } else if (aspectRatio > 0.85) { // Head tilted right
        return true;
    }

    return false;
}

// Update face list
void OpenCvDialog::updateFaceList() {
    faceListWidget->clear();

    for (const FaceInfo& face : detectedFaces) {
        QString status;
        if (face.isRegistered) {
            status = QString("Face %1 - Registered (%2) - Confidence: %3")
                    .arg(face.id)
                    .arg(QString::fromStdString(face.userName))
                    .arg(face.confidence, 0, 'f', 1);
        } else if (currentMode == REGISTRATION_MODE) {
            status = QString("Face %1 - Registering (Samples: %2/%3)")
                    .arg(face.id)
                    .arg(face.samplesCollected)
                    .arg(EXPRESSION_TOTAL * 2);
        } else {
            status = QString("Face %1 - Not Recognized").arg(face.id);
        }

        QListWidgetItem *item = new QListWidgetItem(status);

        // Set color based on status
        if (face.isRegistered) {
            item->setForeground(QColor(46, 204, 113)); // Green
        } else if (currentMode == REGISTRATION_MODE) {
            item->setForeground(QColor(52, 152, 219)); // Blue
        } else {
            item->setForeground(QColor(231, 76, 60)); // Red
        }

        faceListWidget->addItem(item);
    }

    // Update multi-face detection group title
    multiFaceGroup->setTitle(QString("Detected Faces (%1)").arg(detectedFaces.size()));
}

void OpenCvDialog::updateFrame() {
    if (!videoCapture || !videoCapture->isOpened()) {
        if (debugTimer && debugTimer->isActive()) {
            return;
        }
        return;
    }

    try {
        cv::Mat frame;
        if (!videoCapture->read(frame) || frame.empty()) {
            return;
        }

        Mat displayFrame = frame.clone();
        Mat gray;
        cvtColor(frame, gray, COLOR_BGR2GRAY);
        equalizeHist(gray, gray);

        // Detect multiple faces
        vector<Rect> faces = detectMultipleFaces(frame);
        detectedFaces.clear();

        // Process each detected face
        for (size_t i = 0; i < faces.size(); i++) {
            Rect faceRect = faces[i];

            // Create face information
            FaceInfo face;
            face.id = i;
            face.faceRect = faceRect;
            face.samplesCollected = 0;
            face.isRegistered = false;
            face.currentExpression = EXPRESSION_NEUTRAL;

            // Track face movement
            trackFaceMovement(face, frame);

            // Liveness detection
            if (isLivenessTesting) {
                checkLiveness(face, frame);
            }

            // Process according to mode
            Scalar boxColor;
            string label;

            if (currentMode == REGISTRATION_MODE) {
                boxColor = Scalar(0, 255, 0); // Green - Registration mode
                label = "Registering";

                // Show current required expression
                Expression targetExpression = static_cast<Expression>(
                    face.samplesCollected / 2 % EXPRESSION_TOTAL);

                // Display prompt above face box
                string exprText = expressionPrompts[targetExpression].toStdString();
                // 确保文本不为空
                if (exprText.empty()) {
                    exprText = "Neutral";
                }
                putText(displayFrame, exprText,
                       Point(faceRect.x, faceRect.y - 10),
                       FONT_HERSHEY_SIMPLEX, 0.5, boxColor, 2);

            } else {
                // Recognition mode - try to recognize
                Mat faceROI = gray(faceRect);
                Mat resizedFace;
                cv::resize(faceROI, resizedFace, cv::Size(200, 200));


                if (isTrained && !resizedFace.empty()) {
                    int predictedLabel = -1;
                    double confidence = 0.0;

                    try {
                        faceRecognizer->predict(resizedFace, predictedLabel, confidence);

                        if (confidence < 80) { // Confidence threshold
                            face.userName = "User_" + to_string(predictedLabel);
                            face.confidence = confidence;
                            face.isRegistered = true;

                            boxColor = Scalar(255, 0, 0); // Blue - Recognized
                            label = face.userName + " (" + to_string((int)confidence) + ")";
                        } else {
                            boxColor = Scalar(0, 165, 255); // Orange - Not recognized
                            label = "Not Registered";
                        }
                    } catch (...) {
                        boxColor = Scalar(0, 165, 255);
                        label = "Recognition Failed";
                    }
                } else {
                    boxColor = Scalar(0, 165, 255);
                    label = "Not Trained";
                }
            }

            // Draw face box
            rectangle(displayFrame, faceRect, boxColor, 2);

            // Draw label
            putText(displayFrame, label,
                   Point(faceRect.x, faceRect.y - 30),
                   FONT_HERSHEY_SIMPLEX, 0.7, boxColor, 2);

            // Add liveness detection status indicator
            if (face.liveness.isBlinking) {
                putText(displayFrame, "Blinking",
                       Point(faceRect.x, faceRect.y + faceRect.height + 20),
                       FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0, 255, 255), 2);
            }
            if (face.liveness.isSmiling) {
                putText(displayFrame, "Smiling",
                       Point(faceRect.x, faceRect.y + faceRect.height + 40),
                       FONT_HERSHEY_SIMPLEX, 0.5, Scalar(255, 255, 0), 2);
            }
            if (face.liveness.isHeadMoving) {
                putText(displayFrame, "Head Moving",
                       Point(faceRect.x, faceRect.y + faceRect.height + 60),
                       FONT_HERSHEY_SIMPLEX, 0.5, Scalar(255, 0, 255), 2);
            }

            detectedFaces.push_back(face);
        }

        // Update UI list
        updateFaceList();

        // Display mode information
        string modeText = (currentMode == REGISTRATION_MODE) ?
                         "Registration Mode - " + to_string(detectedFaces.size()) + " faces detected" :
                         "Recognition Mode - " + to_string(detectedFaces.size()) + " faces detected";
        putText(displayFrame, modeText, Point(10, 30),
               FONT_HERSHEY_SIMPLEX, 1, Scalar(255, 255, 255), 2);

        // Display liveness detection status
        if (isLivenessTesting) {
            string livenessText = "Liveness Detection Active - ";
            if (currentLivenessType & LIVENESS_BLINK) livenessText += "Blink ";
            if (currentLivenessType & LIVENESS_SMILE) livenessText += "Smile ";
            if (currentLivenessType & LIVENESS_HEAD_MOVE) livenessText += "Head Movement";
            putText(displayFrame, livenessText, Point(10, 60),
                   FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 255), 2);
        }

        // Convert and display image
        Mat rgbFrame;
        cvtColor(displayFrame, rgbFrame, COLOR_BGR2RGB);
        QImage img((uchar*)rgbFrame.data, rgbFrame.cols, rgbFrame.rows,
                   rgbFrame.step, QImage::Format_RGB888);

        QPixmap pixmap = QPixmap::fromImage(img);
        videoLabel->setPixmap(pixmap.scaled(videoLabel->size(),
                                           Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation));

    } catch (const cv::Exception& e) {
        qDebug() << "Frame processing error:" << e.what();
    }
}




void OpenCvDialog::onCaptureClicked()
{
    if (currentMode == REGISTRATION_MODE) {
        // ========== 注册模式逻辑 ==========
        qDebug() << "=== REGISTRATION MODE: Capturing sample ===";

        if (detectedFaces.empty()) {
            QMessageBox::warning(this, "No Face",
                "No face detected! Please position your face in the camera.");
            return;
        }

        // 获取当前帧
        cv::Mat frame;
        if (videoCapture && videoCapture->isOpened()) {
            *videoCapture >> frame;
        } else {
            QMessageBox::warning(this, "Camera Error", "Cannot access camera!");
            return;
        }

        if (frame.empty()) {
            QMessageBox::warning(this, "Frame Error", "Empty frame captured!");
            return;
        }

        Mat gray;
        cvtColor(frame, gray, COLOR_BGR2GRAY);
        equalizeHist(gray, gray);

        // 检测人脸
        vector<Rect> faces = detectMultipleFaces(frame);
        if (faces.empty()) {
            QMessageBox::warning(this, "No Face", "Face moved away! Please reposition.");
            return;
        }

        // 使用第一个人脸
        Rect faceRect = faces[0];
        Mat faceROI = gray(faceRect);
        Mat resizedFace;
        cv::resize(faceROI, resizedFace, cv::Size(200, 200));

        // 确定当前要采集的表情
        int currentSamples = trainingImages.size();
        Expression targetExpression = static_cast<Expression>(
            currentSamples % EXPRESSION_TOTAL);

        qDebug() << "Capturing expression:" << expressionPrompts[targetExpression];

        // 采集样本
        FaceInfo face;
        face.id = 0;
        face.faceRect = faceRect;
        captureExpressionSample(face, targetExpression, resizedFace);

        // 更新进度
        progressBar->setValue(trainingImages.size());

        // 更新UI
        expressionLabel->setText("Captured: " + expressionPrompts[targetExpression]);
        statusLabel->setText(QString("Sample %1 captured. Need %2 more samples.")
                            .arg(trainingImages.size())
                            .arg((EXPRESSION_TOTAL * 2) - trainingImages.size()));

        // 如果采集了足够样本，自动训练
        if (trainingImages.size() >= EXPRESSION_TOTAL * 2) {
            expressionLabel->setText("All samples collected! Training model...");
            QTimer::singleShot(500, this, &OpenCvDialog::trainRecognizer);
        } else {
            // 提示下一个表情
            Expression nextExpression = static_cast<Expression>(
                trainingImages.size() % EXPRESSION_TOTAL);
            instructionLabel->setText("Next: " + expressionPrompts[nextExpression]);
        }

    } else {
        // ========== 识别模式逻辑 ==========
        qDebug() << "=== RECOGNITION MODE: Verifying identity ===";

        // 调用简化的识别函数
        performFaceRecognition();
    }
}

// 新增函数：直接执行人脸识别
void OpenCvDialog::performFaceRecognition()
{
    qDebug() << "=== PERFORMING FACE RECOGNITION ===";
    qDebug() << "Current user:" << currentUsername;
    qDebug() << "Expected label:" << currentLabel;

    if (detectedFaces.empty()) {
        qDebug() << "No faces detected for recognition";
        QMessageBox::warning(this, "No Face",
            "No face detected! Please position your face in the camera.");
        return;
    }

    // 获取当前帧
    cv::Mat frame;
    if (videoCapture && videoCapture->isOpened()) {
        *videoCapture >> frame;
    } else {
        qDebug() << "Camera not accessible";
        QMessageBox::warning(this, "Camera Error", "Cannot access camera!");
        return;
    }

    if (frame.empty()) {
        qDebug() << "Empty frame captured";
        QMessageBox::warning(this, "Frame Error", "Empty frame captured!");
        return;
    }

    Mat gray;
    cvtColor(frame, gray, COLOR_BGR2GRAY);
    equalizeHist(gray, gray);

    bool recognitionSuccessful = false;

    for (FaceInfo& face : detectedFaces) {
        qDebug() << "Processing face ID:" << face.id;

        Mat faceROI = gray(face.faceRect);
        Mat resizedFace;
        cv::resize(faceROI, resizedFace, cv::Size(200, 200));

        if (!resizedFace.empty()) {
            int predictedLabel = -1;
            double confidence = 100.0;

            try {
                faceRecognizer->predict(resizedFace, predictedLabel, confidence);
                qDebug() << "Recognition result - Predicted label:" << predictedLabel
                         << "Confidence:" << confidence
                         << "Expected label:" << currentLabel;

                // 获取预测的用户名
                QString predictedUsername = "Unknown";
                if (labelToUsernameMap.find(predictedLabel) != labelToUsernameMap.end()) {
                    predictedUsername = labelToUsernameMap[predictedLabel];
                    qDebug() << "Predicted username:" << predictedUsername;
                }

                // 验证条件：标签匹配且置信度足够高
                if (predictedLabel == currentLabel && confidence < 60) {
                    qDebug() << "SUCCESS: Recognition passed!";

                    // 检查预测的用户名是否与当前用户匹配
                    if (predictedUsername == currentUsername) {
                        recognitionSuccessful = true;

                        statusLabel->setText(QString("Recognized as %1 (Confidence: %2%)")
                                            .arg(currentUsername).arg(100 - confidence));

                        // 延迟发射信号
                        QTimer::singleShot(500, this, [this]() {
                            qDebug() << "Emitting recognition success signal";
                            emit faceRecognizedSuccess(currentUsername);
                        });

                        // 延迟关闭窗口
                        QTimer::singleShot(800, this, [this]() {
                            qDebug() << "Closing OpenCvDialog window";
                            this->accept();
                        });

                        break;
                    } else {
                        qDebug() << "Username mismatch. Expected:" << currentUsername
                                 << "Got:" << predictedUsername;
                        statusLabel->setText("Recognition failed: User mismatch");
                    }
                } else {
                    qDebug() << "Recognition failed";
                    QString reason;
                    if (predictedLabel != currentLabel) {
                        reason = QString("Expected user '%1' (label: %2), but got '%3' (label: %4)")
                                .arg(currentUsername)
                                .arg(currentLabel)
                                .arg(predictedUsername)
                                .arg(predictedLabel);
                    } else {
                        reason = QString("Confidence too high: %1 (threshold: <60)").arg(confidence);
                    }
                    statusLabel->setText("Recognition failed: " + reason);
                }
            } catch (...) {
                statusLabel->setText("Recognition error occurred");
            }
        }
    }

    if (!recognitionSuccessful) {
        // 显示失败原因
        QString message = QString(
            "Face recognition failed for user: %1\n\n"
            "Possible reasons:\n"
            "1. Face not registered or insufficient samples\n"
            "2. Lighting conditions are poor\n"
            "3. Face angle is not frontal\n"
            "4. Need to re-register face")
            .arg(currentUsername);

        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Recognition Failed");
        msgBox.setText(message);
        msgBox.setIcon(QMessageBox::Warning);

        QPushButton *retryButton = msgBox.addButton("Retry", QMessageBox::ActionRole);
        QPushButton *registerButton = msgBox.addButton("Re-register", QMessageBox::ActionRole);
        QPushButton *cancelButton = msgBox.addButton("Cancel", QMessageBox::RejectRole);

        msgBox.exec();

        if (msgBox.clickedButton() == retryButton) {
            qDebug() << "User chose to retry";
            // 可以在这里添加重试逻辑
        } else if (msgBox.clickedButton() == registerButton) {
            qDebug() << "User chose to re-register";
            switchMode(REGISTRATION_MODE);
        }
    }
}
void OpenCvDialog::simulateCaptureInDebugMode() {
    qDebug() << "Simulating capture in debug mode...";

    if (currentMode == REGISTRATION_MODE && !detectedFaces.empty()) {
        FaceInfo& face = detectedFaces[0];

        // 创建模拟的人脸图像
        cv::Mat simulatedFace(200, 200, CV_8UC1, cv::Scalar(128));

        // 确定目标表情
        Expression targetExpression = static_cast<Expression>(
            face.samplesCollected / 2 % EXPRESSION_TOTAL);

        qDebug() << "Debug mode - Capturing expression:" << expressionPrompts[targetExpression];

        // 模拟捕获样本
        captureExpressionSample(face, targetExpression, simulatedFace);
        face.samplesCollected++;

        // 更新进度条
        progressBar->setValue(face.samplesCollected);

        // 更新UI
        if (face.samplesCollected < EXPRESSION_TOTAL * 2) {
            Expression nextExpression = static_cast<Expression>(
                face.samplesCollected / 2 % EXPRESSION_TOTAL);
            expressionLabel->setText("Current Expression: " + expressionPrompts[nextExpression]);
            statusLabel->setText(QString("Debug: Captured %1 samples").arg(face.samplesCollected));
        } else {
            expressionLabel->setText("All samples collected!");
            statusLabel->setText("Sufficient samples collected in debug mode");

            // 自动训练
            trainRecognizer();
        }

        updateFaceList();
        qDebug() << "Debug capture complete. Total samples:" << face.samplesCollected;
    }
}
// Capture specific expression sample
void OpenCvDialog::captureExpressionSample(FaceInfo &face, Expression expression, Mat &faceROI)
{
    qDebug() << "===== CAPTURE EXPRESSION SAMPLE =====";
    qDebug() << "Face ID:" << face.id;
    qDebug() << "Expression:" << expressionPrompts[expression];
    qDebug() << "User:" << currentUsername << "Label:" << currentLabel;

    // Save sample with current user's label
    faceSamples[currentLabel].push_back(faceROI.clone());
    faceExpressions[currentLabel].push_back(expression);

    // Add to training set with current label
    trainingImages.push_back(faceROI.clone());
    trainingLabels.push_back(currentLabel);  // 关键：使用当前用户的标签

    qDebug() << "TrainingImages size:" << trainingImages.size();
    qDebug() << "TrainingLabels size:" << trainingLabels.size();
    qDebug() << "Current label used:" << currentLabel;

    // 更新 face 的 samplesCollected
    face.samplesCollected = faceSamples[currentLabel].size();
    qDebug() << "Updated face.samplesCollected to:" << face.samplesCollected;
    qDebug() << "===== SAMPLE CAPTURED =====";
}
// Start liveness detection
void OpenCvDialog::startLivenessTest() {
    currentLivenessType = livenessCombo->currentData().toInt();

    if (currentLivenessType == LIVENESS_NONE) {
        isLivenessTesting = false;
        livenessTimer->stop();
        statusLabel->setText("Liveness detection disabled");
        return;
    }

    isLivenessTesting = true;

    // Reset all liveness detection states
    for (FaceInfo& face : detectedFaces) {
        face.liveness = LivenessState();
    }

    // Start liveness detection timer
    livenessTimer->start(500); // Update every 500ms

    QString livenessDesc;
    if (currentLivenessType & LIVENESS_BLINK) livenessDesc += "Blink detection ";
    if (currentLivenessType & LIVENESS_SMILE) livenessDesc += "Smile detection ";
    if (currentLivenessType & LIVENESS_HEAD_MOVE) livenessDesc += "Head movement detection";

    statusLabel->setText("Liveness detection started: " + livenessDesc);
    QMessageBox::information(this, "Liveness Detection",
        "Liveness detection started.\nPlease complete the required actions for verification.\n\nRequired: " + livenessDesc);
}

// Check liveness
void OpenCvDialog::checkLiveness(FaceInfo &face, Mat &frame) {
    Mat gray;
    cvtColor(frame, gray, COLOR_BGR2GRAY);
    equalizeHist(gray, gray);

    if (currentLivenessType & LIVENESS_BLINK) {
        detectBlink(face, gray);
    }

    if (currentLivenessType & LIVENESS_SMILE) {
        detectSmile(face, gray);
    }

    if (currentLivenessType & LIVENESS_HEAD_MOVE) {
        detectHeadMovement(face);
    }
}

// Verify liveness detection
bool OpenCvDialog::verifyLiveness(FaceInfo &face) {
    bool passed = true;
    QString missing;

    if ((currentLivenessType & LIVENESS_BLINK) && face.liveness.blinkCount == 0) {
        passed = false;
        missing += "Blink ";
    }

    if ((currentLivenessType & LIVENESS_SMILE) && face.liveness.smileCount == 0) {
        passed = false;
        missing += "Smile ";
    }

    if ((currentLivenessType & LIVENESS_HEAD_MOVE) && face.liveness.headMoveCount == 0) {
        passed = false;
        missing += "Head movement ";
    }

    if (!passed) {
        qDebug() << "Liveness detection failed, missing:" << missing;
    }

    return passed;
}

// Update liveness detection status display
void OpenCvDialog::updateLivenessStatus() {
    if (detectedFaces.empty()) return;

    FaceInfo& face = detectedFaces[0]; // 只显示第一个人脸的状态

    // 更新活体检测状态显示
    QLabel *blinkLabel = findChild<QLabel*>("blinkLabel");
    QLabel *smileLabel = findChild<QLabel*>("smileLabel");
    QLabel *headLabel = findChild<QLabel*>("headLabel");

    if (blinkLabel) {
        QString blinkText = QString("Blink Count: <b>%1</b>").arg(face.liveness.blinkCount);
        blinkLabel->setText(blinkText);
        blinkLabel->setStyleSheet(face.liveness.isBlinking ?
            "color: #e74c3c;" : "color: #2c3e50;");
    }

    if (smileLabel) {
        QString smileText = face.liveness.isSmiling ?
            QString("Smile Detection: <b>Detected</b> (%1)").arg(face.liveness.smileCount) :
            "Smile Detection: <b>Not Detected</b>";
        smileLabel->setText(smileText);
        smileLabel->setStyleSheet(face.liveness.isSmiling ?
            "color: #e74c3c;" : "color: #2c3e50;");
    }

    if (headLabel) {
        QString headText = face.liveness.isHeadMoving ?
            QString("Head Movement: <b>Moving</b> (%1)").arg(face.liveness.headMoveCount) :
            "Head Movement: <b>Stationary</b>";
        headLabel->setText(headText);
        headLabel->setStyleSheet(face.liveness.isHeadMoving ?
            "color: #e74c3c;" : "color: #2c3e50;");
    }
}

void OpenCvDialog::onStartLivenessTest() {
    startLivenessTest();
}
void OpenCvDialog::switchMode(Mode mode)
{
    currentMode = mode;

    if (mode == REGISTRATION_MODE) {
        titleLabel->setText("Face Registration Mode - Enhanced Edition");

        // 为当前用户分配标签（如果是新用户）
        currentLabel = assignLabelToUser(currentUsername);

        // 清除之前的训练数据（为新注册做准备）
        trainingImages.clear();
        trainingLabels.clear();

        // 重置进度
        progressBar->setValue(0);
        progressBar->setRange(0, EXPRESSION_TOTAL * 2);

        qDebug() << "Starting registration for user:" << currentUsername
                 << "with label:" << currentLabel;
    // 更新按钮状态
    updateModeButtons();

    if (mode == REGISTRATION_MODE) {
        titleLabel->setText("Face Registration Mode - Enhanced Edition");

        // 显示注册相关控件
        progressBar->setValue(0);
        progressBar->setVisible(true);
        expressionLabel->setVisible(true);
        instructionLabel->setVisible(true);

        // 设置初始表达式提示
        expressionLabel->setText("Current Expression: " + expressionPrompts[EXPRESSION_NEUTRAL]);
        instructionLabel->setText("Please maintain neutral expression, click 'Capture Sample' to start");

        statusLabel->setText("Registration Mode: Please capture samples of different expressions as prompted");

        // ========== 关键修复：清除所有旧的训练数据 ==========
        detectedFaces.clear();
        faceSamples.clear();
        faceExpressions.clear();
        trainingImages.clear();
        trainingLabels.clear();

        // 为新用户分配新标签
        auto it = usernameToLabelMap.find(currentUsername);
        if (it != usernameToLabelMap.end()) {
            // 用户已存在，重新注册
            qDebug() << "Re-registering user:" << currentUsername << "with existing label:" << it->second;
        } else {
            // 新用户，分配新标签
            int newLabel = labelCounter++;
            usernameToLabelMap[currentUsername] = newLabel;
            labelToUsernameMap[newLabel] = currentUsername;
            saveLabelMapping(); // 保存映射
            qDebug() << "New user registered:" << currentUsername << "with label:" << newLabel;
        }
        // ========== 修复结束 ==========

    } else { // RECOGNITION_MODE
            titleLabel->setText("Face Recognition Mode - Enhanced Edition");

            // 隐藏注册相关控件
            progressBar->setVisible(false);
            expressionLabel->setVisible(false);
            instructionLabel->setVisible(false);

            statusLabel->setText("Recognition Mode: Detecting and recognizing faces");

            // 检查是否已训练
            if (!isTrained) {
                statusLabel->setText("Warning: No trained model found. Please register first.");
            }
        }

        // 更新人脸列表
    updateModeButtons();
    updateFaceList();
    }
}
    bool OpenCvDialog::isUserRegistered(const QString &username)
    {
        return usernameToLabelMap.find(username) != usernameToLabelMap.end();
    }

// 新增：更新按钮状态函数
void OpenCvDialog::updateModeButtons()
{
    if (currentMode == REGISTRATION_MODE) {
        // 注册模式下
        registerBtn->setEnabled(false);  // 禁用，因为已经是注册模式
        registerBtn->setStyleSheet(
            "QPushButton {"
            "    background-color: #27ae60;"
            "    color: white;"
            "    border-radius: 8px;"
            "    font-size: 14px;"
            "    border: 2px solid #2ecc71;"
            "}"
        );

        recognizeBtn->setEnabled(true);  // 启用识别按钮
        recognizeBtn->setStyleSheet(
            "QPushButton {"
            "    background-color: #3498db;"
            "    color: white;"
            "    border-radius: 8px;"
            "    font-size: 14px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #2980b9;"
            "}"
        );

        captureBtn->setEnabled(true);    // 启用捕获按钮
        captureBtn->setText("Capture Sample");
        captureBtn->setStyleSheet(
            "QPushButton {"
            "    background-color: #e67e22;"
            "    color: white;"
            "    border-radius: 8px;"
            "    font-size: 14px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #d35400;"
            "}"
        );

    } else { // RECOGNITION_MODE
        // 识别模式下
        registerBtn->setEnabled(true);   // 启用注册按钮
        registerBtn->setStyleSheet(
            "QPushButton {"
            "    background-color: #27ae60;"
            "    color: white;"
            "    border-radius: 8px;"
            "    font-size: 14px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #2ecc71;"
            "}"
        );

        recognizeBtn->setEnabled(false); // 禁用，因为已经是识别模式
        recognizeBtn->setStyleSheet(
            "QPushButton {"
            "    background-color: #3498db;"
            "    color: white;"
            "    border-radius: 8px;"
            "    font-size: 14px;"
            "    border: 2px solid #2980b9;"
            "}"
        );

        // 识别模式下：如果已训练，显示"Verify"按钮；否则禁用
        if (isTrained) {
            captureBtn->setEnabled(true);
            captureBtn->setText("Verify Identity");
            captureBtn->setStyleSheet(
                "QPushButton {"
                "    background-color: #9b59b6;"
                "    color: white;"
                "    border-radius: 8px;"
                "    font-size: 14px;"
                "}"
                "QPushButton:hover {"
                "    background-color: #8e44ad;"
                "}"
            );
        } else {
            captureBtn->setEnabled(false);
            captureBtn->setText("No Model (Register First)");
            captureBtn->setStyleSheet(
                "QPushButton {"
                "    background-color: #95a5a6;"
                "    color: white;"
                "    border-radius: 8px;"
                "    font-size: 14px;"
                "}"
            );
        }
    }
}

// Train recognizer function (simplified)
void OpenCvDialog::trainRecognizer()
{
    if (trainingImages.empty()) {
        QMessageBox::warning(this, "No Data", "No training data available!");
        return;
    }

    try {
        statusLabel->setText("Training face recognizer...");
        QApplication::processEvents();

        // 训练识别器
        faceRecognizer->train(trainingImages, trainingLabels);
        isTrained = true;

        // 保存模型
        faceRecognizer->write(modelFilePath.toStdString());

        // 更新并保存标签映射
        updateLabelMapping();

        QString message = QString("Training completed successfully!\n"
                                 "Model saved with %1 samples.\n"
                                 "User: %2 (Label: %3)")
                                 .arg(trainingImages.size())
                                 .arg(currentUsername)
                                 .arg(currentLabel);
        statusLabel->setText(message);

        qDebug() << "Training completed for user:" << currentUsername
                 << "with label:" << currentLabel
                 << "samples:" << trainingImages.size();

        QMessageBox::information(this, "Training Complete",
            "Model trained successfully!\n\n"
            "User: " + currentUsername + "\n"
            "Label: " + QString::number(currentLabel) + "\n"
            "Samples: " + QString::number(trainingImages.size()));

        // 自动切换到识别模式
        switchMode(RECOGNITION_MODE);

    } catch (const cv::Exception& e) {
        QMessageBox::critical(this, "Training Error",
            QString("Training failed: %1").arg(e.what()));
    }
}
void OpenCvDialog::onRegisterClicked() {
    switchMode(REGISTRATION_MODE);
}

void OpenCvDialog::onRecognizeClicked() {
    if (!isTrained) {
        QMessageBox::warning(this, "Not Trained",
            "No face model trained yet. Please register faces first.");
        switchMode(REGISTRATION_MODE);
        return;
    }

    switchMode(RECOGNITION_MODE);
}

void OpenCvDialog::onBackClicked() {
    qDebug() << "OpenCvDialog: Back button clicked, cleaning up...";

    // Immediately stop all processing
    isProcessing = false;

    // Stop timers
    if (timer && timer->isActive()) {
        timer->stop();
    }

    if (debugTimer && debugTimer->isActive()) {
        debugTimer->stop();
    }

    if (livenessTimer && livenessTimer->isActive()) {
        livenessTimer->stop();
    }

    // Release camera
    if (videoCapture && videoCapture->isOpened()) {
        videoCapture->release();
        QThread::msleep(100); // Wait for release
        delete videoCapture;
        videoCapture = nullptr;
    }

    // Cleanup Qt events
    QApplication::processEvents();

    // Delay a bit before emitting signal
    QTimer::singleShot(50, this, [this]() {
        emit backToMain();
        this->close();
    });
}

void OpenCvDialog::onSaveClicked() {
    if (trainingImages.empty()) {
        QMessageBox::warning(this, "No Data", "No training data to save!");
        return;
    }

    // Save training data
    saveTrainingData();

    // Save model
    if (isTrained) {
        faceRecognizer->write(modelFilePath.toStdString());
    }

    QMessageBox::information(this, "Save Successful",
        "Training data and model saved successfully!");
}

void OpenCvDialog::onLoadClicked() {
    // Load model
    try {
        if (QFile::exists(modelFilePath)) {
            faceRecognizer->read(modelFilePath.toStdString());
            isTrained = true;

            // Load training data
            loadTrainingData();

            statusLabel->setText(QString("Model loaded successfully!\n"
                                       "Training samples: %1")
                                       .arg(trainingImages.size()));
        } else {
            QMessageBox::warning(this, "File Not Found",
                "Model file not found. Please train a model first.");
        }
    } catch (const cv::Exception& e) {
        QMessageBox::critical(this, "Load Error",
            QString("Failed to load model: %1").arg(e.what()));
    }
}

void OpenCvDialog::loadTrainingData() {
    // Can be extended to load training data from files
    if (QFile::exists(modelFilePath)) {
        try {
            faceRecognizer->read(modelFilePath.toStdString());
            isTrained = true;
            statusLabel->setText("Model loaded from disk.");
        } catch (...) {
            isTrained = false;
        }
    }
}

void OpenCvDialog::saveTrainingData() {
    // Can be extended to save training data to files
    statusLabel->setText("Training data saved.");
}

void OpenCvDialog::resetCamera() {
    qDebug() << "Resetting camera resources...";

    // Completely clean old resources
    if (videoCapture) {
        if (videoCapture->isOpened()) {
            videoCapture->release();
        }
        delete videoCapture;
        videoCapture = nullptr;
    }

    if (timer && timer->isActive()) {
        timer->stop();
    }

    if (livenessTimer && livenessTimer->isActive()) {
        livenessTimer->stop();
    }

    // Reset OpenCV camera
    cv::destroyAllWindows();

    // Clean up possible residual resources
    QApplication::processEvents();
    QThread::msleep(200); // Give system time to release resources
}




void OpenCvDialog::createDebugCamera() {
    qDebug() << "Creating debug camera...";

    // Create debug timer
    debugTimer = new QTimer(this);

    // Create debug image
    cv::Mat debugFrame(480, 640, CV_8UC3, cv::Scalar(50, 50, 50));

    // Add debug text
    cv::putText(debugFrame, "DEBUG MODE: No Camera", cv::Point(50, 150),
                cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 255), 2);
    cv::putText(debugFrame, "Camera not available", cv::Point(50, 200),
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 255), 2);
    cv::putText(debugFrame, "User: " + currentUsername.toStdString(),
                cv::Point(50, 250), cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2);

    // Use QString to wrap string
    QString modeText = "Mode: " + (currentMode == REGISTRATION_MODE ?
                       QString("Registration") : QString("Recognition"));
    cv::putText(debugFrame, modeText.toStdString(),
                cv::Point(50, 300), cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2);

    // Simulate a "face" box for testing
    cv::rectangle(debugFrame, cv::Rect(200, 100, 240, 240), cv::Scalar(0, 255, 0), 2);
    cv::putText(debugFrame, "Simulated Face", cv::Point(210, 90),
                cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 255, 0), 2);

    // Connect timer signal
    connect(debugTimer, &QTimer::timeout, [this, debugFrame]() {
        // Convert Mat to QImage
        cv::Mat rgbFrame;
        cv::cvtColor(debugFrame.clone(), rgbFrame, cv::COLOR_BGR2RGB);
        QImage img((uchar*)rgbFrame.data, rgbFrame.cols, rgbFrame.rows,
                  rgbFrame.step, QImage::Format_RGB888);

        // Set to QLabel
        QPixmap pixmap = QPixmap::fromImage(img);
        videoLabel->setPixmap(pixmap.scaled(videoLabel->size(),
                                           Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation));

        // Update time display
        QString timeText = QString("Time: %1").arg(QDateTime::currentDateTime().toString("hh:mm:ss"));
        cv::Mat currentFrame = debugFrame.clone();
        cv::putText(currentFrame, timeText.toStdString(), cv::Point(50, 350),
                    cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(255, 255, 255), 2);

        // Update display
        cv::cvtColor(currentFrame, rgbFrame, cv::COLOR_BGR2RGB);
        QImage newImg((uchar*)rgbFrame.data, rgbFrame.cols, rgbFrame.rows,
                     rgbFrame.step, QImage::Format_RGB888);
        videoLabel->setPixmap(QPixmap::fromImage(newImg.scaled(videoLabel->size(),
                                                              Qt::KeepAspectRatio,
                                                              Qt::SmoothTransformation)));
    });

    debugTimer->start(1000); // Update once per second
    statusLabel->setText("Debug Mode: Using simulated camera");

    // Disable camera-dependent functions
    captureBtn->setEnabled(true); // Enable for debug mode
    captureBtn->setText("Capture (Debug Mode)");
    captureBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #95a5a6;"
        "    color: white;"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "}"
    );
}

cv::Mat OpenCvDialog::detectAndCropFace(cv::Mat &frame) {
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::equalizeHist(gray, gray);

    std::vector<cv::Rect> faces;
    faceCascade.detectMultiScale(gray, faces, 1.1, 3, 0, cv::Size(30, 30));

    if (faces.empty()) {
        return cv::Mat();
    }

    // Take the largest face
    cv::Rect faceRect = faces[0];
    for (size_t i = 1; i < faces.size(); i++) {
        if (faces[i].area() > faceRect.area()) {
            faceRect = faces[i];
        }
    }

    // Crop face region and resize
    cv::Mat face = gray(faceRect);
    cv::Mat resizedFace;
    cv::resize(face, resizedFace, cv::Size(200, 200));

    return resizedFace;
}
// 分配标签给用户
int OpenCvDialog::assignLabelToUser(const QString &username)
{
    // 检查用户是否已有标签
    auto it = usernameToLabelMap.find(username);
    if (it != usernameToLabelMap.end()) {
        return it->second;  // 返回已有标签
    }

    // 为新用户分配新标签
    int newLabel = labelCounter++;
    usernameToLabelMap[username] = newLabel;
    labelToUsernameMap[newLabel] = username;

    qDebug() << "Assigned new label" << newLabel << "to user" << username;

    // 保存映射
    saveLabelMapping();

    return newLabel;
}

// 保存标签映射到文件
void OpenCvDialog::saveLabelMapping()
{
    QString mappingFile = "label_mapping.txt";
    QFile file(mappingFile);

    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);

        // 写入所有映射
        for (const auto& pair : usernameToLabelMap) {
            out << pair.first << "," << pair.second << "\n";
        }

        file.close();
        qDebug() << "Label mapping saved to" << mappingFile;
    } else {
        qDebug() << "Failed to save label mapping:" << file.errorString();
    }
}

// 加载标签映射
void OpenCvDialog::loadLabelMapping()
{
    QString mappingFile = "label_mapping.txt";
    QFile file(mappingFile);

    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        usernameToLabelMap.clear();
        labelToUsernameMap.clear();

        while (!in.atEnd()) {
            QString line = in.readLine();
            QStringList parts = line.split(",");

            if (parts.size() == 2) {
                QString username = parts[0];
                int label = parts[1].toInt();

                usernameToLabelMap[username] = label;
                labelToUsernameMap[label] = username;

                // 更新标签计数器
                if (label >= labelCounter) {
                    labelCounter = label + 1;
                }

                qDebug() << "Loaded mapping:" << username << "->" << label;
            }
        }

        file.close();
        qDebug() << "Loaded" << usernameToLabelMap.size() << "label mappings";
    }
}

// 更新映射（当用户重新注册时）
void OpenCvDialog::updateLabelMapping()
{
    // 确保当前用户在映射中
    if (usernameToLabelMap.find(currentUsername) == usernameToLabelMap.end()) {
        usernameToLabelMap[currentUsername] = currentLabel;
        labelToUsernameMap[currentLabel] = currentUsername;
        saveLabelMapping();
    }
}


OpenCvDialog::~OpenCvDialog() {
    qDebug() << "OpenCvDialog: Starting cleanup...";

    // 1. Stop all timers
    if (timer && timer->isActive()) {
        qDebug() << "Stopping main timer...";
        timer->stop();
        delete timer;
        timer = nullptr;
    }

    if (debugTimer && debugTimer->isActive()) {
        qDebug() << "Stopping debug timer...";
        debugTimer->stop();
        delete debugTimer;
        debugTimer = nullptr;
    }

    if (livenessTimer && livenessTimer->isActive()) {
        qDebug() << "Stopping liveness timer...";
        livenessTimer->stop();
        delete livenessTimer;
        livenessTimer = nullptr;
    }

    // 2. Release camera resources
    if (videoCapture) {
        qDebug() << "Releasing video capture...";
        if (videoCapture->isOpened()) {
            videoCapture->release();
            // Wait a moment for camera to fully release
            QThread::msleep(100);
        }
        delete videoCapture;
        videoCapture = nullptr;
    }

    // 3. Clean up Qt event loop
    QApplication::processEvents();

    qDebug() << "OpenCvDialog: Cleanup completed";
}
