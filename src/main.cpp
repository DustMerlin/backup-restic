#include "main_window.h"
#include <QApplication>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    QCoreApplication::setApplicationName("BackupRestoreApp");
    QCoreApplication::setApplicationVersion("1.0");
    
    MainWindow window;
    window.show();
    
    return app.exec();
}