#include "LoginWindow.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    //start the application
    QApplication app(argc, argv);
    LoginWindow login;
    login.show();
    return app.exec();
}
