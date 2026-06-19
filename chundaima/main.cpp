#include "dialog.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 创建并显示主窗口
    Dialog w;
    w.show();

    return a.exec();
}
