#include <QGuiApplication>
#include <QQuickWindow>

#include <glacierapp.h>

// GlacierApp::app() makes it a single instance application; the window keeps the arguments of a second start in its
// "received" property and the activation token in "token", where the steps of single-instance.steps look for them.
int main(int argc, char* argv[])
{
    QGuiApplication* app = GlacierApp::app(argc, argv);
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
