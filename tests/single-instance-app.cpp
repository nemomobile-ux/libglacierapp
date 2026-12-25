#include <QGuiApplication>
#include <QQuickWindow>
#include <QThread>

#include <glacierapp.h>

// GlacierApp::app() makes it a single instance application; the window keeps the arguments of a second start in its
// "received" property and the activation token in "token", where the steps of single-instance.steps look for them.
int main(int argc, char* argv[])
{
    QGuiApplication* app = GlacierApp::app(argc, argv);
    // A hung instance for single-instance-hung.sh: it owns the D-Bus service and never answers
    if (qEnvironmentVariableIsSet("SINGLE_INSTANCE_HANG")) {
        QThread::sleep(60);
    }
    QQuickWindow* window = GlacierApp::showWindow(QStringLiteral(SINGLE_INSTANCE_QML));
    if (!window) {
        return 2;
    }
    QObject::connect(GlacierApp::instance(), &GlacierApp::argumentsReceived, window,
        [window](const QStringList& arguments) {
            window->setProperty("received", arguments.join(" "));
            window->setProperty("token", qEnvironmentVariable("XDG_ACTIVATION_TOKEN"));
        });
    return app->exec();
}
