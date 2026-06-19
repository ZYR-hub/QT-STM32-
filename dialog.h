//#ifndef DIALOG_H
//#define DIALOG_H

//#include <QDialog>
//#include <QMap>
//#include <QLineEdit>

//// 前向声明
//class OpenCvDialog;
//class ControlPanel;

//class Dialog : public QDialog
//{
//    Q_OBJECT

//public:
//    explicit Dialog(QWidget *parent = nullptr);
//    ~Dialog();

//protected:
//    bool eventFilter(QObject *obj, QEvent *event) override;

//private:
//    // 添加清理函数
//    void cleanupLayout();
//    void safeDeleteWidget(QWidget *widget);
//    QString dataFilePath;
//    ControlPanel *controlPanel = nullptr;
//    OpenCvDialog *faceRecognitionDialog = nullptr;

//    enum LayoutState { WELCOME_LAYOUT, LOGIN_LAYOUT, REGISTER_LAYOUT };
//    LayoutState currentLayout;

//    // 布局显示函数
//    void showWelcomeLayout();
//    void showLoginLayout();
//    void showRegisterLayout();

//    void setBackgroundImage(const QString &imagePath);
//    void logSignalConnections();
//    QMap<QString, QString> readUserData();
//    void saveUserData(const QMap<QString, QString> &userData);

//    QLineEdit *loginUserInput = nullptr;
//    QLineEdit *loginPassInput = nullptr;
//    QLineEdit *registerUserInput = nullptr;
//    QLineEdit *registerPassInput = nullptr;
//    QLineEdit *registerConfirmPassInput = nullptr;

//private slots:
//    // 欢迎界面按钮槽函数
//    void onWelcomeLoginClicked();
//    void onWelcomeRegisterClicked();

//    // 登录界面按钮槽函数
//    void onLoginSubmitClicked();
//    void onLoginBackClicked();
//    void onLoginRegisterLinkClicked();

//    // 注册界面按钮槽函数
//    void onRegisterSubmitClicked();
//    void onRegisterBackClicked();
//    void onRegisterLoginLinkClicked();

//    // 人脸识别相关槽函数
//    void onFaceRecognitionBack();

//    // 控制面板相关槽函数
//    void onControlPanelBack();
//void onFaceRecognitionSuccess(const QString &username);
//    // 启动功能
//    void startFaceRecognition(const QString &username);
//    void startControlPanel(const QString &username);
//};

//#endif // DIALOG_H
#ifndef DIALOG_H
#define DIALOG_H

#include <QDialog>
#include <QMap>
#include <QLineEdit>

// 前向声明
class OpenCvDialog;
class ControlPanel;

class Dialog : public QDialog
{
    Q_OBJECT

public:
    explicit Dialog(QWidget *parent = nullptr);
    ~Dialog();

protected:
    // 只保留一个 eventFilter 声明
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    // 添加清理函数
    void cleanupLayout();
    void safeDeleteWidget(QWidget *widget);
    QString dataFilePath;
    ControlPanel *controlPanel = nullptr;
    OpenCvDialog *faceRecognitionDialog = nullptr;
    bool isAdminMode = false;
      QString adminPassword = "admin123";  // 默认管理员密码，可以修改
      QPushButton *adminBtn = nullptr;     // 管理员按钮
    enum LayoutState { WELCOME_LAYOUT, LOGIN_LAYOUT, REGISTER_LAYOUT };
    LayoutState currentLayout;

    // 布局显示函数
    void showWelcomeLayout();
    void showLoginLayout();
    void showRegisterLayout();

    void setBackgroundImage(const QString &imagePath);
    void logSignalConnections();
    QMap<QString, QString> readUserData();
    void saveUserData(const QMap<QString, QString> &userData);

    QLineEdit *loginUserInput = nullptr;
    QLineEdit *loginPassInput = nullptr;
    QLineEdit *registerUserInput = nullptr;
    QLineEdit *registerPassInput = nullptr;
    QLineEdit *registerConfirmPassInput = nullptr;

private slots:
    // 欢迎界面按钮槽函数
    void onWelcomeLoginClicked();
    void onWelcomeRegisterClicked();

    // 登录界面按钮槽函数
    void onLoginSubmitClicked();
    void onLoginBackClicked();
    void onLoginRegisterLinkClicked();

    // 注册界面按钮槽函数
    void onRegisterSubmitClicked();
    void onRegisterBackClicked();
    void onRegisterLoginLinkClicked();

    void onAdminClicked();
    void onAdminAuthenticated();
    void onAdminRegisterClicked();


    // 人脸识别相关槽函数
    void onFaceRecognitionBack();

    // 控制面板相关槽函数
    void onControlPanelBack();
    void onFaceRecognitionSuccess(const QString &username);

    // 启动功能
    void startFaceRecognition(const QString &username);
    void startControlPanel(const QString &username);
};

#endif // DIALOG_H
