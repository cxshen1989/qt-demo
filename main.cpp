#include "mainwindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("QtDemo"));
    app.setApplicationDisplayName(QStringLiteral("Qt Demo"));
    QApplication::setStyle(QStringLiteral("Fusion"));

    QFont f = app.font();
    f.setPointSize(10);
    app.setFont(f);

    MainWindow w;
    w.show();

    return app.exec();
}
