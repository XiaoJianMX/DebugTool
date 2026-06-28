#include "mainwindow.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName(QStringLiteral("DebugAssistant"));
    a.setOrganizationName(QStringLiteral("DebugAssistant"));

    MainWindow w;
    w.show();
    return a.exec();
}
