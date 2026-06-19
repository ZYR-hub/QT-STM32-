#ifndef DIALOG_H
#define DIALOG_H

#include <QApplication>
#include <QDialog>
#include <QMap>
#include <QLineEdit>

namespace Ui {
class Dialog;
}

class Dialog : public QDialog
{
    Q_OBJECT

public:
    explicit Dialog(QWidget *parent = 0);
    ~Dialog();

private:
    // 由于我们手动创建UI，所以不需要使用UI文件
    // Ui::Dialog *ui;
    QString dataFilePath;

    // 当前布局状态
    enum LayoutState { WELCOME_LAYOUT, LOGIN_LAYOUT, REGISTER_LAYOUT };
    LayoutState currentLayout;

    // 布局显示函数
    void showWelcomeLayout();
    void showLoginLayout();
    void showRegisterLayout();
    // 添加背景图片函数
    void setBackgroundImage(const QString &imagePath);
    // 用户数据操作
    QMap<QString, QString> readUserData();
    void saveUserData(const QMap<QString, QString> &userData);

    // 输入框指针（用于在布局函数中操作）
    QLineEdit *loginUserInput;
    QLineEdit *loginPassInput;
    QLineEdit *registerUserInput;
    QLineEdit *registerPassInput;
    QLineEdit *registerConfirmPassInput;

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
};

#endif // DIALOG_H
