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

Dialog::Dialog(QWidget *parent) :
    QDialog(parent),
    currentLayout(WELCOME_LAYOUT),
    loginUserInput(nullptr),
    loginPassInput(nullptr),
    registerUserInput(nullptr),
    registerPassInput(nullptr),
    registerConfirmPassInput(nullptr)
{
    // 设置窗口标题
    this->setWindowTitle("Login & Register System");

    // 初始化数据文件路径
    dataFilePath = "users.txt";

    // 后台输出程序启动信息
    qDebug() << "==============================";
    qDebug() << "Login System Started";
    qDebug() << "Data file path:" << dataFilePath;
    qDebug() << "==============================";

    // 检查用户数据文件，如果不存在则创建
    QFile file(dataFilePath);
    if (!file.exists()) {
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.close();
            qDebug() << "User data file created";
        }
    } else {
        qDebug() << "User data file already exists";
    }

    // 读取并显示当前用户数量
    QMap<QString, QString> userData = readUserData();
    qDebug() << "Current registered users:" << userData.size();

    // 设置窗口初始大小，根据图片比例调整
    this->resize(1200, 700);  // 增加窗口大小

    // ========== 设置初始布局为欢迎界面 ==========
    showWelcomeLayout();
}

// 设置背景图片函数
void Dialog::setBackgroundImage(const QString &imagePath) {
    // 检查图片是否存在
    QFile imageFile(imagePath);
    if (imageFile.exists()) {
        // 使用样式表设置背景图片
        QString styleSheet = QString(
            "QDialog {"
            "    background-image: url(%1);"
            "    background-repeat: no-repeat;"
            "    background-position: center;"
            "    background-size: cover;"
            "}"
            // 为标签添加透明背景，使文字更清晰
            "QLabel {"
            "    background-color: transparent;"  // 改为透明
            "    color: white;"  // 设置文字颜色为白色
            "    font-weight: bold;"  // 加粗字体
            "}"
            // 为标题标签设置特殊样式
            "QLabel#titleLabel {"
            "    font-size: 32px;"
            "    color: #FFD700;"  // 金色
            "    text-shadow: 2px 2px 4px rgba(0, 0, 0, 0.8);"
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
    // 清除现有布局
    QLayout *oldLayout = this->layout();
    if (oldLayout) {
        QLayoutItem *item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            if (item->widget()) {
                item->widget()->setParent(nullptr);
                delete item->widget();
            }
            delete item;
        }
        delete oldLayout;
    }

    // 创建主水平布局 - 左侧大量空白，右侧内容
    QHBoxLayout *mainLayout = new QHBoxLayout(this);

    // 左侧添加大量弹簧，将内容推到右侧
    mainLayout->addStretch(4);  // 左侧弹簧，数值越大内容越靠右

    // 创建右侧内容区域
    QWidget *rightContent = new QWidget(this);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightContent);
    rightLayout->setAlignment(Qt::AlignCenter);
    rightLayout->setSpacing(20);
    rightLayout->setContentsMargins(30, 50, 50, 50);  // 增加右边距

    // 添加顶部标题
    QLabel *titleLabel = new QLabel("Welcome to Login System", rightContent);
    titleLabel->setObjectName("titleLabel");  // 设置对象名用于样式表
    QFont titleFont("Arial", 28, QFont::Bold);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(
        "QLabel {"
        "    color: #FFD700;"  // 金色
        "    text-shadow: 3px 3px 5px rgba(0, 0, 0, 0.8);"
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
        "    text-shadow: 1px 1px 3px rgba(0, 0, 0, 0.8);"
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

    // 注册按钮
    QPushButton *registerBtn = new QPushButton("Register", buttonContainer);
    registerBtn->setObjectName("registerBtn");  // 设置对象名用于样式表
    registerBtn->setFont(buttonFont);
    registerBtn->setMinimumHeight(50);
    registerBtn->setMinimumWidth(200);
    connect(registerBtn, SIGNAL(clicked()), this, SLOT(onWelcomeRegisterClicked()));

    buttonLayout->addWidget(loginBtn);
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
        "    text-shadow: 1px 1px 2px rgba(0, 0, 0, 0.8);"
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
void Dialog::showLoginLayout() {
    // 清除现有布局
    QLayout *oldLayout = this->layout();
    if (oldLayout) {
        QLayoutItem *item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            if (item->widget()) {
                item->widget()->setParent(nullptr);
                delete item->widget();
            }
            delete item;
        }
        delete oldLayout;
    }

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
        "    text-shadow: 2px 2px 4px rgba(0, 0, 0, 0.8);"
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
        "    text-shadow: 1px 1px 2px rgba(0, 0, 0, 0.8);"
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
        "    text-shadow: 1px 1px 2px rgba(0, 0, 0, 0.8);"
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
        "    text-shadow: 1px 1px 2px rgba(0, 0, 0, 0.8);"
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
void Dialog::showRegisterLayout() {
    // 清除现有布局
    QLayout *oldLayout = this->layout();
    if (oldLayout) {
        QLayoutItem *item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            if (item->widget()) {
                item->widget()->setParent(nullptr);
                delete item->widget();
            }
            delete item;
        }
        delete oldLayout;
    }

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
        "    text-shadow: 2px 2px 4px rgba(0, 0, 0, 0.8);"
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
        "    text-shadow: 1px 1px 2px rgba(0, 0, 0, 0.8);"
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
        "    text-shadow: 1px 1px 2px rgba(0, 0, 0, 0.8);"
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
        "    text-shadow: 1px 1px 2px rgba(0, 0, 0, 0.8);"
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
        "    text-shadow: 1px 1px 2px rgba(0, 0, 0, 0.8);"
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

// 登录界面按钮槽函数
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
            QMessageBox::information(this, "Login Successful",
                "Welcome back, " + username + "!\n\n"
                "Login successful!");
            loginUserInput->clear();
            loginPassInput->clear();
            showWelcomeLayout(); // 返回欢迎界面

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

void Dialog::onLoginBackClicked() {
    showWelcomeLayout();
}

void Dialog::onLoginRegisterLinkClicked() {
    showRegisterLayout();
}

// 注册界面按钮槽函数
void Dialog::onRegisterSubmitClicked() {
    if (!registerUserInput || !registerPassInput || !registerConfirmPassInput) return;

    QString username = registerUserInput->text().trimmed();
    QString password = registerPassInput->text();
    QString confirmPassword = registerConfirmPassInput->text();

    qDebug() << "Registration attempt for user:" << username;

    // 验证输入是否为空
    if (username.isEmpty() || password.isEmpty() || confirmPassword.isEmpty()) {
        QMessageBox::warning(this, "Registration Failed", "All fields are required!");
        return;
    }

    // 验证用户名长度
    if (username.length() < 3) {
        QMessageBox::warning(this, "Registration Failed", "Username must be at least 3 characters long!");
        return;
    }

    // 验证密码长度
    if (password.length() < 6) {
        QMessageBox::warning(this, "Registration Failed", "Password must be at least 6 characters long!");
        return;
    }

    // 验证密码匹配
    if (password != confirmPassword) {
        QMessageBox::warning(this, "Registration Failed", "Passwords do not match!");
        return;
    }

    // 读取现有用户数据
    QMap<QString, QString> userData = readUserData();

    // 检查用户是否已存在
    if (userData.contains(username)) {
        QMessageBox::critical(this, "Registration Failed", "Username already exists!");
        qDebug() << "Registration failed: Username already exists:" << username;
        return;
    }

    // 添加新用户
    userData[username] = password;

    // 保存用户数据
    saveUserData(userData);

    // 显示注册成功消息
    QMessageBox::information(this, "Registration Successful",
                            "Account created successfully!\n"
                            "You can now login with your new account.");

    // 后台输出成功信息
    qDebug() << "Registration successful for user:" << username;
    qDebug() << "Total registered users now:" << userData.size();

    registerUserInput->clear();
    registerPassInput->clear();
    registerConfirmPassInput->clear();
    showLoginLayout(); // 切换到登录界面
}

void Dialog::onRegisterBackClicked() {
    showWelcomeLayout();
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
    QFile file(dataFilePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        QMapIterator<QString, QString> i(userData);
        int count = 0;
        while (i.hasNext()) {
            i.next();
            out << i.key() << "," << i.value() << "\n";
            count++;
        }
        file.close();
        qDebug() << "Saved" << count << "user records to file";
    } else {
        qDebug() << "Failed to open user data file for writing";
    }
}

Dialog::~Dialog()
{
    // 后台输出程序结束信息
    qDebug() << "==============================";
    qDebug() << "Login System Shutting Down";
    qDebug() << "==============================";
}
