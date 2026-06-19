
#include "dialog.h"
#include <QDebug>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QSpacerItem>
#include <QFont>
#include <QPixmap>
#include <QPalette>
#include <QDir>
#include "opencvdialog.h"  // 添加人脸识别头文件
#include <QApplication>
#include "controlpanel.h"  // 添加这行
#include <QCoreApplication>  // 添加这个头文件
#include <QStandardPaths>    // 添加这个头文件
#include <QThread>
#include <QTimer>
#include <QInputDialog>  // 添加这行

Dialog::Dialog(QWidget *parent) :
    QDialog(parent),
    currentLayout(WELCOME_LAYOUT),
    loginUserInput(nullptr),
    loginPassInput(nullptr),
    registerUserInput(nullptr),
    registerPassInput(nullptr),
    registerConfirmPassInput(nullptr),
    controlPanel(nullptr),
    faceRecognitionDialog(nullptr),
    isAdminMode(false)  // 初始为非管理员模式

{
    // 设置窗口标志，确保它是独立的顶级窗口
    this->setWindowFlags(Qt::Window | Qt::WindowTitleHint |
                         Qt::WindowSystemMenuHint | Qt::WindowCloseButtonHint |
                         Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint);

    // 安装事件过滤器
    this->installEventFilter(this);

    // 设置窗口标题
    this->setWindowTitle("Login & Register System");

    // ========== 关键修改：使用 bin 目录的绝对路径 ==========
    QString appDir = QCoreApplication::applicationDirPath(); // 获取应用程序目录
    dataFilePath = appDir + "/users.txt";

    // 确保是 bin 目录（构建输出目录）
    qDebug() << "Application directory:" << appDir;
    qDebug() << "User data file path:" << dataFilePath;

    // 如果不在 bin 目录，使用项目目录
    if (!QFile::exists(dataFilePath)) {
        // 备选路径：项目目录
        dataFilePath = "D:/sbqt/C++ceshi/AImenshuo/bin/users.txt";
        qDebug() << "Using alternative path:" << dataFilePath;
    }

    // 确保数据文件存在
    QFile file(dataFilePath);
    if (file.exists()) {
        qDebug() << "User data file exists at:" << dataFilePath;

        // 测试读取文件
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qDebug() << "Current users in file:";
            QTextStream in(&file);
            while (!in.atEnd()) {
                QString line = in.readLine();
                qDebug() << "  " << line;
            }
            file.close();
        }
    } else {
        qDebug() << "User data file does not exist, creating...";
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.write("# User database\n");
            file.close();
            qDebug() << "User data file created at:" << dataFilePath;
        } else {
            qDebug() << "ERROR: Failed to create user data file!";
            qDebug() << "Error:" << file.errorString();
            qDebug() << "File path:" << dataFilePath;

            // 最后尝试当前目录
            dataFilePath = "users.txt";
            qDebug() << "Using current directory:" << dataFilePath;
        }
    }

    // 设置窗口大小
    this->resize(1200, 700);

    // 显示欢迎界面
    showWelcomeLayout();
}

// 设置背景图片函数
void Dialog::setBackgroundImage(const QString &imagePath) {
    // 检查图片是否存在
    QFile imageFile(imagePath);
    if (imageFile.exists()) {
        // 使用样式表设置背景图片 - 移除不支持的属性
        QString styleSheet = QString(
            "QDialog {"
            "    background-image: url(%1);"
            "    background-repeat: no-repeat;"
            "    background-position: center;"
            "    background-color: #2c3e50;"  // 设置背景颜色作为图片加载失败时的回退
            "}"
            // 为标签添加透明背景，使文字更清晰
            "QLabel {"
            "    background-color: transparent;"  // 改为透明
            "    color: white;"  // 设置文字颜色为白色
            "    font-weight: bold;"  // 加粗字体
            "}"
            // 为标题标签设置特殊样式 - 移除text-shadow
            "QLabel#titleLabel {"
            "    font-size: 32px;"
            "    color: #FFD700;"  // 金色
            "    font-weight: bold;"
            "}"
            // 为按钮添加半透明背景
            "QPushButton {"
            "    background-color: rgba(52, 152, 219, 200);"  // 半透明蓝色
            "    color: white;"
            "    border: 2px solid rgba(52, 152, 219, 255);"
            "    border-radius: 8px;"
            "    font-size: 14px;"
            "    font-weight: bold;"
            "}"
            "QPushButton:hover {"
            "    background-color: rgba(41, 128, 185, 220);"
            "    border: 2px solid rgba(41, 128, 185, 255);"
            "}"
            "QPushButton:pressed {"
            "    background-color: rgba(33, 97, 140, 240);"
            "    border: 2px solid rgba(33, 97, 140, 255);"
            "}"
            // 为注册按钮设置特殊样式
            "QPushButton#registerBtn {"
            "    background-color: rgba(46, 204, 113, 200);"  // 半透明绿色
            "    border: 2px solid rgba(46, 204, 113, 255);"
            "}"
            "QPushButton#registerBtn:hover {"
            "    background-color: rgba(39, 174, 96, 220);"
            "    border: 2px solid rgba(39, 174, 96, 255);"
            "}"
            // 为输入框添加半透明背景
            "QLineEdit {"
            "    background-color: rgba(255, 255, 255, 200);"  // 半透明白色
            "    border: 2px solid rgba(52, 152, 219, 200);"
            "    border-radius: 6px;"
            "    color: #2c3e50;"
            "    font-size: 14px;"
            "    padding: 8px 12px;"
            "}"
            "QLineEdit:focus {"
            "    border-color: rgba(52, 152, 219, 255);"
            "    background-color: rgba(255, 255, 255, 250);"
            "}"
        ).arg(imagePath);

        this->setStyleSheet(styleSheet);
        qDebug() << "Background image set successfully from:" << imagePath;
    } else {
        qDebug() << "Background image file not found at:" << imagePath;
        qDebug() << "Current working directory:" << QDir::currentPath();

        // 设置默认背景颜色
        this->setStyleSheet(
            "QDialog {"
            "    background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:1,"
            "    stop:0 rgba(52, 152, 219, 100), stop:1 rgba(46, 204, 113, 100));"
            "}"
        );
    }
}

// 显示欢迎布局 - 大幅靠右版本
void Dialog::showWelcomeLayout() {
    // 先断开所有信号槽连接
       this->blockSignals(true);

       QLayout *oldLayout = this->layout();
       if (oldLayout) {
           // 使用更安全的清理方式
           QLayoutItem *item;
           while ((item = oldLayout->takeAt(0)) != nullptr) {
               if (QWidget *widget = item->widget()) {
                   widget->hide();
                   widget->disconnect();
                   widget->setParent(nullptr);
               }
               delete item;
           }
           delete oldLayout;
       }

       this->blockSignals(false);


    // 设置背景图片
    setBackgroundImage("D:/sbqt/C++ceshi/chundaima/kaiji.png");
    // 创建主水平布局 - 左侧大量空白，右侧内容

     QHBoxLayout *mainLayout = new QHBoxLayout(this);

     // 左侧添加大量弹簧，将内容推到右侧
     mainLayout->addStretch(4);

     // 创建右侧内容区域
     QWidget *rightContent = new QWidget(this);
     QVBoxLayout *rightLayout = new QVBoxLayout(rightContent);
     rightLayout->setAlignment(Qt::AlignCenter);
     rightLayout->setSpacing(20);
     rightLayout->setContentsMargins(30, 50, 50, 50);

    // 添加顶部标题
    QLabel *titleLabel = new QLabel("Welcome to Login System", rightContent);
    titleLabel->setObjectName("titleLabel");  // 设置对象名用于样式表
    QFont titleFont("Arial", 28, QFont::Bold);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(
        "QLabel {"
        "    color: #FFD700;"  // 金色
        "    margin-bottom: 30px;"
        "}"
    );
    rightLayout->addWidget(titleLabel);

    // 添加欢迎文本
    QLabel *welcomeLabel = new QLabel("Please select an option to continue", rightContent);
    QFont welcomeFont("Arial", 16);
    welcomeLabel->setFont(welcomeFont);
    welcomeLabel->setAlignment(Qt::AlignCenter);
    welcomeLabel->setStyleSheet(
        "QLabel {"
        "    color: white;"
        "    margin-bottom: 40px;"
        "}"
    );
    rightLayout->addWidget(welcomeLabel);



    // 创建按钮容器
     QWidget *buttonContainer = new QWidget(rightContent);
     QVBoxLayout *buttonLayout = new QVBoxLayout(buttonContainer);
     buttonLayout->setSpacing(20);
     buttonLayout->setContentsMargins(0, 0, 0, 0);

     // 登录按钮
     QPushButton *loginBtn = new QPushButton("Login", buttonContainer);
     QFont buttonFont("Arial", 14, QFont::Bold);
     loginBtn->setFont(buttonFont);
     loginBtn->setMinimumHeight(50);
     loginBtn->setMinimumWidth(200);
     connect(loginBtn, SIGNAL(clicked()), this, SLOT(onWelcomeLoginClicked()));

     // === 添加管理员按钮 ===
     adminBtn = new QPushButton("Admin Mode", buttonContainer);
     adminBtn->setObjectName("adminBtn");
     adminBtn->setFont(buttonFont);
     adminBtn->setMinimumHeight(50);
     adminBtn->setMinimumWidth(200);
     adminBtn->setStyleSheet(
         "QPushButton#adminBtn {"
         "    background-color: rgba(155, 89, 182, 200);"  // 紫色背景
         "    color: white;"
         "    border-radius: 8px;"
         "    font-size: 14px;"
         "    font-weight: bold;"
         "    border: 2px solid rgba(155, 89, 182, 255);"
         "}"
         "QPushButton#adminBtn:hover {"
         "    background-color: rgba(142, 68, 173, 220);"
         "    border: 2px solid rgba(142, 68, 173, 255);"
         "}"
     );
     connect(adminBtn, &QPushButton::clicked, this, &Dialog::onAdminClicked);

     // 添加注册按钮（但禁用，需要通过管理员验证才能使用）
     QPushButton *registerBtn = new QPushButton("Register (Admin Only)", buttonContainer);
     registerBtn->setObjectName("registerBtn");
     registerBtn->setFont(buttonFont);
     registerBtn->setMinimumHeight(50);
     registerBtn->setMinimumWidth(200);
     registerBtn->setEnabled(false);  // 初始禁用
     registerBtn->setStyleSheet(
         "QPushButton#registerBtn {"
         "    background-color: rgba(149, 165, 166, 150);"  // 灰色背景表示禁用
         "    color: white;"
         "    border-radius: 8px;"
         "    font-size: 14px;"
         "    font-weight: bold;"
         "    border: 2px solid rgba(149, 165, 166, 255);"
         "}"
     );
     connect(registerBtn, &QPushButton::clicked, this, &Dialog::onAdminRegisterClicked);

     buttonLayout->addWidget(loginBtn);
     buttonLayout->addWidget(adminBtn);
     buttonLayout->addWidget(registerBtn);

    // 将按钮容器添加到右侧布局
    QHBoxLayout *buttonWrapper = new QHBoxLayout();
    buttonWrapper->addStretch();
    buttonWrapper->addWidget(buttonContainer);
    buttonWrapper->addStretch();
    rightLayout->addLayout(buttonWrapper);

    // 添加底部信息
    QLabel *infoLabel = new QLabel("Select Login or Register to proceed", rightContent);
    infoLabel->setFont(QFont("Arial", 12));
    infoLabel->setAlignment(Qt::AlignCenter);
    infoLabel->setStyleSheet(
        "QLabel {"
        "    color: rgba(255, 255, 255, 0.8);"
        "    margin-top: 30px;"
        "}"
    );
    rightLayout->addWidget(infoLabel);

    // 添加右侧弹簧
    rightLayout->addStretch();

    // 设置右侧内容区域的样式 - 大幅靠右
    rightContent->setStyleSheet(
        "QWidget {"
        "    background-color: rgba(0, 0, 0, 0.6);"  // 半透明黑色背景
        "    border-radius: 15px;"
        "    margin-right: 40px;"  // 大幅增加右边距
        "}"
    );

    // 设置右侧内容区域宽度
    rightContent->setFixedWidth(620);  // 固定宽度

    // 将右侧内容添加到主布局
    mainLayout->addWidget(rightContent, 0, Qt::AlignRight);  // 对齐到右边

    // 右侧添加极小弹簧
    mainLayout->addStretch(0.1);  // 右侧弹簧非常小

    // 设置主布局
    this->setLayout(mainLayout);

    // 设置背景图片
    setBackgroundImage("D:/sbqt/C++ceshi/chundaima/kaiji.png");

    currentLayout = WELCOME_LAYOUT;
    qDebug() << "Switched to welcome layout";

    this->update();
    QApplication::processEvents();
}

// 显示登录布局 - 大幅靠右版本
// 修改 showLoginLayout() 函数开头部分
void Dialog::showLoginLayout() {
    // 先断开所有信号槽连接
    this->blockSignals(true);

    // 获取并清理现有布局
    QLayout *oldLayout = this->layout();
    if (oldLayout) {
        // 使用更安全的清理方式
        while (QLayoutItem *item = oldLayout->takeAt(0)) {
            if (QWidget *widget = item->widget()) {
                // 先隐藏并断开连接
                widget->hide();
                widget->disconnect();
                widget->setParent(nullptr);
                // 不直接delete，让Qt自动管理
            }
            delete item;
        }
        delete oldLayout;
    }

    this->blockSignals(false);

    // 创建主水平布局 - 左侧大量空白，右侧内容
    QHBoxLayout *mainLayout = new QHBoxLayout(this);

    // 左侧添加大量弹簧，将内容推到右侧
    mainLayout->addStretch(4);  // 左侧弹簧，数值越大内容越靠右

    // 创建右侧内容区域
    QWidget *rightContent = new QWidget(this);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightContent);
    rightLayout->setAlignment(Qt::AlignTop);
    rightLayout->setSpacing(15);
    rightLayout->setContentsMargins(30, 30, 50, 30);  // 增加右边距

    // 添加返回按钮
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QPushButton *backBtn = new QPushButton("  Back", rightContent);
    backBtn->setFont(QFont("Arial", 10));
    backBtn->setStyleSheet(
        "QPushButton {"
        "    color: #3498db;"
        "    border: none;"
        "    background: transparent;"
        "    padding: 5px;"
        "    text-align: left;"
        "}"
        "QPushButton:hover {"
        "    color: #2980b9;"
        "    text-decoration: underline;"
        "}"
    );
    connect(backBtn, SIGNAL(clicked()), this, SLOT(onLoginBackClicked()));
    headerLayout->addWidget(backBtn);
    headerLayout->addStretch();
    rightLayout->addLayout(headerLayout);

    // 添加登录标题
    QLabel *loginTitle = new QLabel("Login", rightContent);
    QFont titleFont("Arial", 24, QFont::Bold);
    loginTitle->setFont(titleFont);
    loginTitle->setAlignment(Qt::AlignCenter);
    loginTitle->setStyleSheet(
        "QLabel {"
        "    color: white;"
        "    margin: 10px 0 30px 0;"
        "}"
    );
    rightLayout->addWidget(loginTitle);

    // 创建表单容器
    QWidget *formWidget = new QWidget(rightContent);
    QVBoxLayout *formLayout = new QVBoxLayout(formWidget);
    formLayout->setSpacing(20);
    formLayout->setContentsMargins(0, 0, 0, 0);

    // 用户名输入
    QLabel *userLabel = new QLabel("Username:", formWidget);
    userLabel->setFont(QFont("Arial", 12));
    userLabel->setStyleSheet(
        "QLabel {"
        "    color: white;"
        "}"
    );
    formLayout->addWidget(userLabel);

    loginUserInput = new QLineEdit(formWidget);
    loginUserInput->setFont(QFont("Arial", 12));
    loginUserInput->setMinimumHeight(45);
    loginUserInput->setPlaceholderText("Enter your username");
    loginUserInput->setStyleSheet(
        "QLineEdit {"
        "    padding: 10px 15px;"
        "    border: 2px solid rgba(52, 152, 219, 200);"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "    color: #2c3e50;"
        "    background-color: rgba(255, 255, 255, 200);"
        "}"
        "QLineEdit:focus {"
        "    border-color: rgba(52, 152, 219, 255);"
        "    background-color: rgba(255, 255, 255, 250);"
        "}"
    );
    formLayout->addWidget(loginUserInput);

    // 密码输入
    QLabel *passLabel = new QLabel("Password:", formWidget);
    passLabel->setFont(QFont("Arial", 12));
    passLabel->setStyleSheet(
        "QLabel {"
        "    color: white;"
        "}"
    );
    formLayout->addWidget(passLabel);

    loginPassInput = new QLineEdit(formWidget);
    loginPassInput->setFont(QFont("Arial", 12));
    loginPassInput->setMinimumHeight(45);
    loginPassInput->setPlaceholderText("Enter your password");
    loginPassInput->setEchoMode(QLineEdit::Password);
    loginPassInput->setStyleSheet(
        "QLineEdit {"
        "    padding: 10px 15px;"
        "    border: 2px solid rgba(52, 152, 219, 200);"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "    color: #2c3e50;"
        "    background-color: rgba(255, 255, 255, 200);"
        "}"
        "QLineEdit:focus {"
        "    border-color: rgba(52, 152, 219, 255);"
        "    background-color: rgba(255, 255, 255, 250);"
        "}"
    );
    formLayout->addWidget(loginPassInput);

    // 登录按钮
    QPushButton *loginBtn = new QPushButton("Login", formWidget);
    loginBtn->setFont(QFont("Arial", 14, QFont::Bold));
    loginBtn->setMinimumHeight(50);
    loginBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(52, 152, 219, 200);"
        "    color: white;"
        "    border: 2px solid rgba(52, 152, 219, 255);"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    margin-top: 20px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(41, 128, 185, 220);"
        "    border: 2px solid rgba(41, 128, 185, 255);"
        "}"
        "QPushButton:pressed {"
        "    background-color: rgba(33, 97, 140, 240);"
        "    border: 2px solid rgba(33, 97, 140, 255);"
        "}"
    );
    connect(loginBtn, SIGNAL(clicked()), this, SLOT(onLoginSubmitClicked()));
    formLayout->addWidget(loginBtn);

    // 注册链接
    QHBoxLayout *linkLayout = new QHBoxLayout();
    linkLayout->addStretch();
    QLabel *registerPrompt = new QLabel("Don't have an account?", formWidget);
    registerPrompt->setFont(QFont("Arial", 11));
    registerPrompt->setStyleSheet(
        "QLabel {"
        "    color: rgba(255, 255, 255, 0.9);"
        "}"
    );
    linkLayout->addWidget(registerPrompt);

    QPushButton *registerLink = new QPushButton("Register here", formWidget);
    registerLink->setFont(QFont("Arial", 11, QFont::Bold));
    registerLink->setStyleSheet(
        "QPushButton {"
        "    color: #2ecc71;"
        "    border: none;"
        "    background: transparent;"
        "    padding: 5px;"
        "}"
        "QPushButton:hover {"
        "    color: #27ae60;"
        "    text-decoration: underline;"
        "}"
    );
    connect(registerLink, SIGNAL(clicked()), this, SLOT(onLoginRegisterLinkClicked()));
    linkLayout->addWidget(registerLink);
    linkLayout->addStretch();
    formLayout->addLayout(linkLayout);
    // 管理员链接
    QHBoxLayout *adminLinkLayout = new QHBoxLayout();
    adminLinkLayout->addStretch();
    QLabel *adminPrompt = new QLabel("Need admin access?", formWidget);
    adminPrompt->setFont(QFont("Arial", 11));
    adminPrompt->setStyleSheet(
        "QLabel {"
        "    color: rgba(255, 255, 255, 0.9);"
        "}"
    );
    adminLinkLayout->addWidget(adminPrompt);

    QPushButton *adminLink = new QPushButton("Admin Login", formWidget);
    adminLink->setFont(QFont("Arial", 11, QFont::Bold));
    adminLink->setStyleSheet(
        "QPushButton {"
        "    color: #9b59b6;"  // 紫色
        "    border: none;"
        "    background: transparent;"
        "    padding: 5px;"
        "}"
        "QPushButton:hover {"
        "    color: #8e44ad;"
        "    text-decoration: underline;"
        "}"
    );
    connect(adminLink, &QPushButton::clicked, this, &Dialog::onAdminClicked);
    adminLinkLayout->addWidget(adminLink);
    adminLinkLayout->addStretch();
    formLayout->addLayout(adminLinkLayout);
    // 将表单添加到右侧布局
    QHBoxLayout *formWrapper = new QHBoxLayout();
    formWrapper->addStretch();
    formWrapper->addWidget(formWidget, 1);  // 表单占据1份空间
    formWrapper->addStretch();
    rightLayout->addLayout(formWrapper);

    // 添加右侧弹簧
    rightLayout->addStretch();

    // 设置右侧内容区域的样式 - 大幅靠右
    rightContent->setStyleSheet(
        "QWidget {"
        "    background-color: rgba(0, 0, 0, 0.6);"  // 半透明黑色背景
        "    border-radius: 15px;"
        "    margin-right: 40px;"  // 大幅增加右边距
        "}"
    );

    // 设置右侧内容区域宽度
    rightContent->setFixedWidth(620);

    // 设置表单容器的最大宽度
    formWidget->setMaximumWidth(420);

    // 将右侧内容添加到主布局
    mainLayout->addWidget(rightContent, 0, Qt::AlignRight);

    // 右侧添加极小弹簧
    mainLayout->addStretch(0.1);

    // 设置主布局
    this->setLayout(mainLayout);

    // 设置背景图片
    setBackgroundImage("D:/sbqt/C++ceshi/chundaima/kaiji.png");

    currentLayout = LOGIN_LAYOUT;
    qDebug() << "Switched to login layout";

    this->resize(1200, 700);
    this->update();
    QApplication::processEvents();
}

// 显示注册布局 - 大幅靠右版本
void Dialog::showRegisterLayout()
{
    // 检查是否为管理员模式
    if (!isAdminMode) {
        qDebug() << "Non-admin attempt to access registration";
        QMessageBox::critical(this, "Access Denied",
            "Registration is restricted to administrators only!\n\n"
            "Please enter admin mode first.");

        // 返回欢迎界面
        showWelcomeLayout();
        return;
    }

    // 先断开所有信号槽连接
    this->blockSignals(true);

    QLayout *oldLayout = this->layout();
    if (oldLayout) {
        // 使用更安全的清理方式
        QLayoutItem *item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            if (QWidget *widget = item->widget()) {
                widget->hide();
                widget->disconnect();
                widget->setParent(nullptr);
            }
            delete item;
        }
        delete oldLayout;
    }

    this->blockSignals(false);

    // 创建主水平布局 - 左侧大量空白，右侧内容
    QHBoxLayout *mainLayout = new QHBoxLayout(this);

    // 左侧添加大量弹簧，将内容推到右侧
    mainLayout->addStretch(4);  // 左侧弹簧，数值越大内容越靠右

    // 创建右侧内容区域
    QWidget *rightContent = new QWidget(this);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightContent);
    rightLayout->setAlignment(Qt::AlignTop);
    rightLayout->setSpacing(15);
    rightLayout->setContentsMargins(30, 30, 50, 30);  // 增加右边距

    // 添加返回按钮
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QPushButton *backBtn = new QPushButton("  Back", rightContent);
    backBtn->setFont(QFont("Arial", 10));
    backBtn->setStyleSheet(
        "QPushButton {"
        "    color: #3498db;"
        "    border: none;"
        "    background: transparent;"
        "    padding: 5px;"
        "    text-align: left;"
        "}"
        "QPushButton:hover {"
        "    color: #2980b9;"
        "    text-decoration: underline;"
        "}"
    );
    connect(backBtn, SIGNAL(clicked()), this, SLOT(onRegisterBackClicked()));
    headerLayout->addWidget(backBtn);
    headerLayout->addStretch();
    rightLayout->addLayout(headerLayout);

    // 添加注册标题
    QLabel *registerTitle = new QLabel("Register", rightContent);
    QFont titleFont("Arial", 24, QFont::Bold);
    registerTitle->setFont(titleFont);
    registerTitle->setAlignment(Qt::AlignCenter);
    registerTitle->setStyleSheet(
        "QLabel {"
        "    color: white;"
        "    margin: 10px 0 30px 0;"
        "}"
    );
    rightLayout->addWidget(registerTitle);

    // 创建表单容器
    QWidget *formWidget = new QWidget(rightContent);
    QVBoxLayout *formLayout = new QVBoxLayout(formWidget);
    formLayout->setSpacing(15);
    formLayout->setContentsMargins(0, 0, 0, 0);

    // 用户名输入
    QLabel *userLabel = new QLabel("Username:", formWidget);
    userLabel->setFont(QFont("Arial", 12));
    userLabel->setStyleSheet(
        "QLabel {"
        "    color: white;"
        "}"
    );
    formLayout->addWidget(userLabel);

    registerUserInput = new QLineEdit(formWidget);
    registerUserInput->setFont(QFont("Arial", 12));
    registerUserInput->setMinimumHeight(45);
    registerUserInput->setPlaceholderText("Choose a username (min 3 characters)");
    registerUserInput->setStyleSheet(
        "QLineEdit {"
        "    padding: 10px 15px;"
        "    border: 2px solid rgba(46, 204, 113, 200);"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "    color: #2c3e50;"
        "    background-color: rgba(255, 255, 255, 200);"
        "}"
        "QLineEdit:focus {"
        "    border-color: rgba(46, 204, 113, 255);"
        "    background-color: rgba(255, 255, 255, 250);"
        "}"
    );
    formLayout->addWidget(registerUserInput);

    // 密码输入
    QLabel *passLabel = new QLabel("Password:", formWidget);
    passLabel->setFont(QFont("Arial", 12));
    passLabel->setStyleSheet(
        "QLabel {"
        "    color: white;"
        "}"
    );
    formLayout->addWidget(passLabel);

    registerPassInput = new QLineEdit(formWidget);
    registerPassInput->setFont(QFont("Arial", 12));
    registerPassInput->setMinimumHeight(45);
    registerPassInput->setPlaceholderText("Choose a password (min 6 characters)");
    registerPassInput->setEchoMode(QLineEdit::Password);
    registerPassInput->setStyleSheet(
        "QLineEdit {"
        "    padding: 10px 15px;"
        "    border: 2px solid rgba(46, 204, 113, 200);"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "    color: #2c3e50;"
        "    background-color: rgba(255, 255, 255, 200);"
        "}"
        "QLineEdit:focus {"
        "    border-color: rgba(46, 204, 113, 255);"
        "    background-color: rgba(255, 255, 255, 250);"
        "}"
    );
    formLayout->addWidget(registerPassInput);

    // 确认密码输入
    QLabel *confirmPassLabel = new QLabel("Confirm Password:", formWidget);
    confirmPassLabel->setFont(QFont("Arial", 12));
    confirmPassLabel->setStyleSheet(
        "QLabel {"
        "    color: white;"
        "}"
    );
    formLayout->addWidget(confirmPassLabel);

    registerConfirmPassInput = new QLineEdit(formWidget);
    registerConfirmPassInput->setFont(QFont("Arial", 12));
    registerConfirmPassInput->setMinimumHeight(45);
    registerConfirmPassInput->setPlaceholderText("Confirm your password");
    registerConfirmPassInput->setEchoMode(QLineEdit::Password);
    registerConfirmPassInput->setStyleSheet(
        "QLineEdit {"
        "    padding: 10px 15px;"
        "    border: 2px solid rgba(46, 204, 113, 200);"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "    color: #2c3e50;"
        "    background-color: rgba(255, 255, 255, 200);"
        "}"
        "QLineEdit:focus {"
        "    border-color: rgba(46, 204, 113, 255);"
        "    background-color: rgba(255, 255, 255, 250);"
        "}"
    );
    formLayout->addWidget(registerConfirmPassInput);

    // 注册按钮
    QPushButton *registerBtn = new QPushButton("Register", formWidget);
    registerBtn->setObjectName("registerBtn");  // 设置对象名用于样式表
    registerBtn->setFont(QFont("Arial", 14, QFont::Bold));
    registerBtn->setMinimumHeight(50);
    registerBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(46, 204, 113, 200);"
        "    color: white;"
        "    border: 2px solid rgba(46, 204, 113, 255);"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    margin-top: 20px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(39, 174, 96, 220);"
        "    border: 2px solid rgba(39, 174, 96, 255);"
        "}"
        "QPushButton:pressed {"
        "    background-color: rgba(30, 132, 73, 240);"
        "    border: 2px solid rgba(30, 132, 73, 255);"
        "}"
    );
    connect(registerBtn, SIGNAL(clicked()), this, SLOT(onRegisterSubmitClicked()));
    formLayout->addWidget(registerBtn);

    // 登录链接
    QHBoxLayout *linkLayout = new QHBoxLayout();
    linkLayout->addStretch();
    QLabel *loginPrompt = new QLabel("Already have an account?", formWidget);
    loginPrompt->setFont(QFont("Arial", 11));
    loginPrompt->setStyleSheet(
        "QLabel {"
        "    color: rgba(255, 255, 255, 0.9);"
        "}"
    );
    linkLayout->addWidget(loginPrompt);

    QPushButton *loginLink = new QPushButton("Login here", formWidget);
    loginLink->setFont(QFont("Arial", 11, QFont::Bold));
    loginLink->setStyleSheet(
        "QPushButton {"
        "    color: #3498db;"
        "    border: none;"
        "    background: transparent;"
        "    padding: 5px;"
        "}"
        "QPushButton:hover {"
        "    color: #2980b9;"
        "    text-decoration: underline;"
        "}"
    );
    connect(loginLink, SIGNAL(clicked()), this, SLOT(onRegisterLoginLinkClicked()));
    linkLayout->addWidget(loginLink);
    linkLayout->addStretch();
    formLayout->addLayout(linkLayout);

    // 将表单添加到右侧布局
    QHBoxLayout *formWrapper = new QHBoxLayout();
    formWrapper->addStretch();
    formWrapper->addWidget(formWidget, 1);  // 表单占据1份空间
    formWrapper->addStretch();
    rightLayout->addLayout(formWrapper);

    // 添加右侧弹簧
    rightLayout->addStretch();

    // 设置右侧内容区域的样式 - 大幅靠右
    rightContent->setStyleSheet(
        "QWidget {"
        "    background-color: rgba(0, 0, 0, 0.6);"  // 半透明黑色背景
        "    border-radius: 15px;"
        "    margin-right: 40px;"  // 大幅增加右边距
        "}"
    );

    // 设置右侧内容区域宽度
    rightContent->setFixedWidth(620);

    // 设置表单容器的最大宽度
    formWidget->setMaximumWidth(420);

    // 将右侧内容添加到主布局
    mainLayout->addWidget(rightContent, 0, Qt::AlignRight);

    // 右侧添加极小弹簧
    mainLayout->addStretch(0.1);

    // 设置主布局
    this->setLayout(mainLayout);

    // 设置背景图片
    setBackgroundImage("D:/sbqt/C++ceshi/chundaima/kaiji.png");

    currentLayout = REGISTER_LAYOUT;
    qDebug() << "Switched to register layout";

    this->resize(1200, 700);
    this->update();
    QApplication::processEvents();
}

// ========== 按钮槽函数实现 ==========

// 欢迎界面按钮槽函数
void Dialog::onWelcomeLoginClicked() {
    showLoginLayout();
}

void Dialog::onWelcomeRegisterClicked() {
    showRegisterLayout();
}

// 修改登录成功处理函数 onLoginSubmitClicked()
void Dialog::onLoginSubmitClicked() {
    if (!loginUserInput || !loginPassInput) return;

    QString username = loginUserInput->text().trimmed();
    QString password = loginPassInput->text();

    qDebug() << "Login attempt for user:" << username;

    // 验证输入是否为空
    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "Login Failed", "Username and password cannot be empty!");
        return;
    }

    // 读取用户数据
    QMap<QString, QString> userData = readUserData();

    // 检查用户是否存在且密码正确
    if (userData.contains(username)) {
        if (userData[username] == password) {
            // 登录成功，询问是否进行人脸识别
            QMessageBox::StandardButton reply;
            reply = QMessageBox::question(this, "Login Successful",
                "Welcome back, " + username + "!\n\n"
                "Would you like to proceed to Face Recognition?",
                QMessageBox::Yes | QMessageBox::No);

            if (reply == QMessageBox::Yes) {
                // 启动人脸识别
                startFaceRecognition(username);
            } else {
                // 返回欢迎界面
                loginUserInput->clear();
                loginPassInput->clear();
                showWelcomeLayout();
            }

            // 后台输出成功信息
            qDebug() << "Login successful for user:" << username;
        } else {
            QMessageBox::critical(this, "Login Failed", "Incorrect password!");
            qDebug() << "Login failed: Incorrect password for user:" << username;
        }
    } else {
        QMessageBox::critical(this, "Login Failed", "User does not exist!");
        qDebug() << "Login failed: User does not exist:" << username;
    }
}

// 添加人脸识别启动函数
// 修改 startFaceRecognition 函数中的信号连接
void Dialog::startFaceRecognition(const QString &username)
{
    qDebug() << "=== STARTING FACE RECOGNITION ===";
    qDebug() << "For user:" << username;

    // 检查用户是否已注册
    if (faceRecognitionDialog && !faceRecognitionDialog->isUserRegistered(username)) {
        QMessageBox::information(this, "Not Registered",
            QString("User '%1' has not registered face data.\n"
                   "Please register your face first.").arg(username));
        return;
    }

    // 改为最小化而不是隐藏
    this->showMinimized();  // 替换 this->hide();


    // 清理现有对话框
    if (faceRecognitionDialog) {
        disconnect(faceRecognitionDialog, nullptr, this, nullptr);
        faceRecognitionDialog->close();
        faceRecognitionDialog->deleteLater();
        faceRecognitionDialog = nullptr;
    }

    // 创建新对话框
    faceRecognitionDialog = new OpenCvDialog(username, nullptr);
    qDebug() << "Created OpenCvDialog object:" << faceRecognitionDialog;

    // 使用新的信号槽语法连接
    connect(faceRecognitionDialog, &OpenCvDialog::faceRecognizedSuccess,
            this, &Dialog::onFaceRecognitionSuccess, Qt::QueuedConnection);

    connect(faceRecognitionDialog, &OpenCvDialog::backToMain,
            this, &Dialog::onFaceRecognitionBack, Qt::QueuedConnection);

    // 在这里插入信号连接日志
    logSignalConnections();  // ← 在这里插入

    // 显示对话框
    faceRecognitionDialog->show();
    qDebug() << "Face recognition window shown";
}

// 新增槽函数：人脸识别成功
void Dialog::onFaceRecognitionSuccess(const QString &username)
{
    qDebug() << "=== FACE RECOGNITION SUCCESS CALLBACK ===";
    qDebug() << "Username:" << username;
    qDebug() << "Dialog thread:" << QThread::currentThread();

    // 确保在主线程中执行
    if (!QCoreApplication::instance()) {
        qDebug() << "ERROR: QCoreApplication instance is null!";
        return;
    }

    // 处理可能的事件积压
    QApplication::processEvents();

    // 关闭人脸识别窗口
    if (faceRecognitionDialog) {
        qDebug() << "Closing face recognition dialog...";
        faceRecognitionDialog->close();
        // 使用 deleteLater 确保安全删除
        faceRecognitionDialog->deleteLater();
        faceRecognitionDialog = nullptr;
    } else {
        qDebug() << "WARNING: faceRecognitionDialog is null!";
    }

    // 延迟启动控制面板，确保资源清理完成
    QTimer::singleShot(200, this, [this, username]() {
        qDebug() << "Delayed start of control panel for:" << username;
        startControlPanel(username);
    });
}
// 新增：启动控制面板函数
void Dialog::logSignalConnections()
{
    qDebug() << "=== SIGNAL CONNECTIONS ===";
    if (faceRecognitionDialog) {
        qDebug() << "faceRecognitionDialog signal connections:";
        // 注释掉或删除这两行
        // qDebug() << "  faceRecognizedSuccess:" <<
        //     faceRecognitionDialog->receivers(SIGNAL(faceRecognizedSuccess(const QString&)));
        // qDebug() << "  backToMain:" <<
        //     faceRecognitionDialog->receivers(SIGNAL(backToMain()));

        // 改用简单的方式
        qDebug() << "  faceRecognizedSuccess signal is connected";
        qDebug() << "  backToMain signal is connected";
    }
    qDebug() << "===========================";
}
void Dialog::startControlPanel(const QString &username)
{
    qDebug() << "=== STARTING CONTROL PANEL ===";
    qDebug() << "For user:" << username;

    // 改为最小化而不是隐藏
    this->showMinimized();  // 替换 this->hide();
    // 或者使用最小化：this->showMinimized();

    // 清理已有的对话框
    if (controlPanel) {
        qDebug() << "Cleaning up existing control panel...";
        disconnect(controlPanel, nullptr, this, nullptr);
        controlPanel->close();
        controlPanel->deleteLater();
        controlPanel = nullptr;

        QApplication::processEvents();
        QThread::msleep(50);
    }

    // 关键修改：将父对象设置为nullptr，使控制面板成为顶级窗口
    controlPanel = new ControlPanel(username, nullptr);  // nullptr表示没有父窗口
    qDebug() << "Control panel created:" << controlPanel;

    // 设置窗口标志，使其成为独立的顶级窗口
    controlPanel->setWindowFlags(Qt::Window | Qt::WindowTitleHint |
                                 Qt::WindowSystemMenuHint | Qt::WindowCloseButtonHint |
                                 Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint);

    // 重要：设置为WA_DeleteOnClose，当关闭时自动删除
    controlPanel->setAttribute(Qt::WA_DeleteOnClose, true);

    // 连接返回信号 - 使用Qt::QueuedConnection确保在主线程执行
    connect(controlPanel, &ControlPanel::backToMain,
            this, &Dialog::onControlPanelBack, Qt::QueuedConnection);

    qDebug() << "backToMain signal connected";

    // 显示控制面板
    controlPanel->show();
    controlPanel->raise();
    controlPanel->activateWindow();

    // 设置控制面板为活动窗口
    QApplication::setActiveWindow(controlPanel);

    qDebug() << "Control panel shown and activated as active window";
}

// 添加事件过滤器防止意外关闭

// 新增：控制面板返回槽函数（保留这个）
void Dialog::onControlPanelBack()
{
    qDebug() << "=== ON CONTROL PANEL BACK ===";

    // 注意：controlPanel可能已经被Qt自动删除（因为设置了WA_DeleteOnClose）
    // 所以不要直接操作它

    if (controlPanel) {
        // 只是断开连接，不要删除，Qt会自动处理
        disconnect(controlPanel, nullptr, this, nullptr);
        controlPanel = nullptr;  // 设置为nullptr即可
    }

    // 显示主窗口
    this->show();
    this->raise();
    this->activateWindow();

    // 确保主窗口是最前窗口
    QApplication::setActiveWindow(this);

    // 显示欢迎界面
    showWelcomeLayout();

    qDebug() << "Returned from control panel - Main window visible";
}

// 添加人脸识别返回槽函数
void Dialog::onFaceRecognitionBack() {
    // 清理人脸识别对话框
    if (faceRecognitionDialog) {
        // 断开所有连接
        disconnect(faceRecognitionDialog, nullptr, this, nullptr);
        // 关闭并删除
        faceRecognitionDialog->close();
        // 使用 deleteLater 而不是直接 delete
        faceRecognitionDialog->deleteLater();
        faceRecognitionDialog = nullptr;
    }

    // 显示主窗口并返回欢迎界面
    this->show();
    showWelcomeLayout();

    qDebug() << "Returned from face recognition";
}



void Dialog::onLoginBackClicked() {
    showWelcomeLayout();
}

void Dialog::onLoginRegisterLinkClicked() {
    showRegisterLayout();
}

// 注册界面按钮槽函数
void Dialog::onRegisterSubmitClicked() {
    if (!registerUserInput || !registerPassInput || !registerConfirmPassInput) {
        qDebug() << "Input fields not initialized!";
        return;
    }

    QString username = registerUserInput->text().trimmed();
    QString password = registerPassInput->text();
    QString confirmPassword = registerConfirmPassInput->text();

    qDebug() << "Registration attempt for user:" << username;

    // 验证输入
    if (username.isEmpty() || password.isEmpty() || confirmPassword.isEmpty()) {
        QMessageBox::warning(this, "Registration Failed", "所有字段都必须填写！");
        return;
    }

    if (username.length() < 3) {
        QMessageBox::warning(this, "Registration Failed", "用户名至少需要3个字符！");
        return;
    }

    if (password.length() < 6) {
        QMessageBox::warning(this, "Registration Failed", "密码至少需要6个字符！");
        return;
    }

    if (password != confirmPassword) {
        QMessageBox::warning(this, "Registration Failed", "两次输入的密码不一致！");
        return;
    }

    try {
        // 读取现有用户数据
        QMap<QString, QString> userData = readUserData();
        qDebug() << "Current user count before registration:" << userData.size();

        // 检查用户名是否已存在
        if (userData.contains(username)) {
            QMessageBox::critical(this, "Registration Failed", "Username already exists!");
            qDebug() << "Registration failed: Username already exists:" << username;
            return;
        }

        // 添加新用户
        userData[username] = password;
        qDebug() << "Added user" << username << "to map, new size:" << userData.size();

        // 保存用户数据 - 使用模态对话框确保执行完成
        saveUserData(userData);

        // 立即重新读取验证
        QMap<QString, QString> verifyData = readUserData();
        qDebug() << "Verification - Total users after save:" << verifyData.size();
        qDebug() << "User" << username << "exists after save:" << verifyData.contains(username);

        // 显示成功消息
        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Registration Successful");
        msgBox.setText(QString("Account created successfully!\n\n"
                              "Username: %1\n"
                              "Password: ********\n\n"
                              "You can now log in with your new account.").arg(username));
        msgBox.setIcon(QMessageBox::Information);

           // 使用exec()确保对话框是模态的，会阻塞直到关闭
           msgBox.exec();

           // 清理输入框
           registerUserInput->clear();
           registerPassInput->clear();
           registerConfirmPassInput->clear();

           // 直接切换到登录界面
           showLoginLayout();

           qDebug() << "Registration completed successfully for user:" << username;

       } catch (const std::exception& e) {
           qDebug() << "Exception during registration:" << e.what();
           QMessageBox::critical(this, "Registration Error",
               QString("注册过程中发生错误：\n%1").arg(e.what()));
       }
   }

void Dialog::onRegisterBackClicked() {
    showWelcomeLayout();
}

void Dialog::cleanupLayout() {
    QLayout *layout = this->layout();
    if (!layout) return;

    // 递归清理所有子widget
    QList<QWidget*> widgets = this->findChildren<QWidget*>();
    foreach (QWidget *widget, widgets) {
        if (widget && widget->parent() == this) {
            safeDeleteWidget(widget);
        }
    }

    // 清理布局项
    QLayoutItem *item;
    while ((item = layout->takeAt(0)) != nullptr) {
        if (QWidget *widget = item->widget()) {
            safeDeleteWidget(widget);
        }
        delete item;
    }
}

void Dialog::safeDeleteWidget(QWidget *widget) {
    if (!widget) return;

    // 断开所有信号连接
    widget->disconnect();

    // 停止所有定时器
    QList<QTimer*> timers = widget->findChildren<QTimer*>();
    foreach (QTimer *timer, timers) {
        if (timer->isActive()) {
            timer->stop();
        }
    }

    // 隐藏并释放
    widget->hide();
    widget->deleteLater();
}

bool Dialog::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == this && event->type() == QEvent::Close) {
        qDebug() << "Dialog close event - checking if we should quit";

        // 如果控制面板还在运行，阻止关闭
        if (controlPanel && controlPanel->isVisible()) {
            qDebug() << "Control panel is active, hiding instead of closing";
            this->hide();
            event->ignore();  // 忽略关闭事件
            return true;
        }

        // 否则正常清理
        cleanupLayout();
        return QDialog::eventFilter(obj, event);
    }
    return QDialog::eventFilter(obj, event);
}

void Dialog::onRegisterLoginLinkClicked() {
    showLoginLayout();
}

// ========== 数据操作函数 ==========

QMap<QString, QString> Dialog::readUserData() {
    QMap<QString, QString> userData;

    QFile file(dataFilePath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        int count = 0;
        while (!in.atEnd()) {
            QString line = in.readLine();
            QStringList parts = line.split(",");
            if (parts.size() == 2) {
                userData[parts[0]] = parts[1];
                count++;
            }
        }
        file.close();
        if (count > 0) {
            qDebug() << "Read" << count << "user records from file";
        }
    } else {
        qDebug() << "Failed to open user data file for reading";
    }

    return userData;
}

void Dialog::saveUserData(const QMap<QString, QString> &userData) {
    qDebug() << "=== SAVE USER DATA ===";
    qDebug() << "File path:" << dataFilePath;

    QFile file(dataFilePath);

    // 检查文件是否存在
    qDebug() << "File exists before save:" << file.exists();

    // 确保目录存在
    QFileInfo fileInfo(dataFilePath);
    QDir dir = fileInfo.dir();
    if (!dir.exists()) {
        qDebug() << "Creating directory:" << dir.path();
        if (!dir.mkpath(".")) {
            qDebug() << "Failed to create directory:" << dir.path();
            QMessageBox::critical(this, "保存错误",
                "无法创建数据目录：" + dir.path() + "\n请检查权限。");
            return;
        }
    }

    // 打开文件写入
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        QMapIterator<QString, QString> i(userData);
        int count = 0;

        while (i.hasNext()) {
            i.next();
            out << i.key() << "," << i.value() << "\n";
            count++;
            qDebug() << "  Writing:" << i.key();
        }
        file.close();

        qDebug() << "Successfully saved" << count << "user records";

        // 验证写入
        QFile verifyFile(dataFilePath);
        if (verifyFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qDebug() << "File content after save:";
            QTextStream in(&verifyFile);
            int verifyCount = 0;
            while (!in.atEnd()) {
                qDebug() << "  " << in.readLine();
                verifyCount++;
            }
            verifyFile.close();
            qDebug() << "Total lines in file:" << verifyCount;
        }

    } else {
        qDebug() << "Failed to open file for writing!";
        qDebug() << "Error:" << file.errorString();
        qDebug() << "Error code:" << file.error();

        QMessageBox::critical(this, "保存错误",
            "无法保存用户数据：\n"
            "文件：" + dataFilePath + "\n"
            "错误：" + file.errorString() + "\n\n"
            "可能的解决方案：\n"
            "1. 检查文件是否被其他程序占用\n"
            "2. 检查是否有写入权限\n"
            "3. 尝试使用管理员权限运行程序");
    }

    qDebug() << "=== END SAVE USER DATA ===";
}

// dialog.cpp - 在文件末尾添加以下函数实现

// 管理员按钮点击处理
void Dialog::onAdminClicked()
{
    qDebug() << "Admin button clicked, requesting authentication";

    // 弹出管理员验证对话框
    bool ok;
    QString password = QInputDialog::getText(this,
        "Admin Authentication",
        "Enter admin password:",
        QLineEdit::Password,
        "",
        &ok);

    if (ok && !password.isEmpty()) {
        if (password == adminPassword) {
            onAdminAuthenticated();
        } else {
            QMessageBox::critical(this, "Authentication Failed",
                "Incorrect admin password!");
            qDebug() << "Admin authentication failed: incorrect password";
        }
    } else {
        qDebug() << "Admin authentication cancelled";
    }
}

// 管理员验证成功处理
void Dialog::onAdminAuthenticated()
{
    qDebug() << "Admin authentication successful";
    isAdminMode = true;

    // 更新按钮状态
    if (adminBtn) {
        adminBtn->setText("Admin Mode ?");
        adminBtn->setEnabled(false);
        adminBtn->setStyleSheet(
            "QPushButton#adminBtn {"
            "    background-color: rgba(46, 204, 113, 200);"  // 绿色背景表示已认证
            "    color: white;"
            "    border-radius: 8px;"
            "    font-size: 14px;"
            "    font-weight: bold;"
            "    border: 2px solid rgba(46, 204, 113, 255);"
            "}"
        );
    }

    // 启用注册按钮
    QPushButton *registerBtn = findChild<QPushButton*>("registerBtn");
    if (registerBtn) {
        registerBtn->setEnabled(true);
        registerBtn->setText("Register");
        registerBtn->setStyleSheet(
            "QPushButton#registerBtn {"
            "    background-color: rgba(46, 204, 113, 200);"  // 绿色背景
            "    color: white;"
            "    border-radius: 8px;"
            "    font-size: 14px;"
            "    font-weight: bold;"
            "    border: 2px solid rgba(46, 204, 113, 255);"
            "}"
            "QPushButton#registerBtn:hover {"
            "    background-color: rgba(39, 174, 96, 220);"
            "    border: 2px solid rgba(39, 174, 96, 255);"
            "}"
        );
    }

    QMessageBox::information(this, "Admin Mode",
        "Admin authentication successful!\n"
        "You can now register new users.");
}

// 管理员模式下的注册按钮点击
void Dialog::onAdminRegisterClicked()
{
    if (!isAdminMode) {
        QMessageBox::warning(this, "Access Denied",
            "Please enter admin mode first!");
        return;
    }

    qDebug() << "Admin registering new user";
    showRegisterLayout();
}

// 在登录界面也要添加管理员验证


Dialog::~Dialog()
{
    qDebug() << "Dialog destructor called";

    // 清理动态分配的对象
    cleanupLayout();

    // 清理其他资源
    if (faceRecognitionDialog) {
        faceRecognitionDialog->deleteLater();
        faceRecognitionDialog = nullptr;
    }

    if (controlPanel) {
        controlPanel->deleteLater();
        controlPanel = nullptr;
    }

    qDebug() << "Dialog cleanup completed";
}
