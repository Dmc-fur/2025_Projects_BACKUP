#include <QApplication>
#include "view/welcomewidget.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    WelcomeWidget *welcome = new WelcomeWidget;
    welcome->show();

    return a.exec();
}
