#include <QGuiApplication>
#include <QQuickWindow>

#include <glacierapp.h>

// Shows the QML file given as the first argument; GlacierApp::showWindow() runs GLACIER_TEST_STEPS on it.
int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    if (argc < 2 || !GlacierApp::showWindow(QString::fromLocal8Bit(argv[1]))) {
        return 2;
    }
    return app.exec();
}
