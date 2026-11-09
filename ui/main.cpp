#include "mainwindow.h"
#include <QApplication>
#include <QFile>


static void loadStyle(QApplication &app, const QString &path)
{
    QFile f(path);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text))
        app.setStyleSheet(QString::fromUtf8(f.readAll()));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");

    loadStyle(app, ":/styles/theme.qss");
    MainWindow w;
    w.show();
    return app.exec();
}