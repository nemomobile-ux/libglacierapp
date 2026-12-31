#include <QGuiApplication>
#include <QPointer>
#include <QQuickWindow>

#include <glacierapp.h>

// An app as the glacier-* apps are written: its window must be gone when exec() returns
int main(int argc, char* argv[])
{
    QGuiApplication* app = GlacierApp::app(argc, argv);
    QPointer<QQuickWindow> window = GlacierApp::showWindow(QString::fromLocal8Bit(argv[1]));
    if (!window) {
        return 2;
    }
    int result = app->exec();
    if (window) {
        return 3;
    }
    return result;
}
