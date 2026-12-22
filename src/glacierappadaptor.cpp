/*
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "glacierappadaptor.h"
#include "glacierapp.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>

GlacierAppAdaptor::GlacierAppAdaptor(GlacierApp* app)
    : QDBusAbstractAdaptor(app)
    , m_app(app)
{
}

// The application handles the arguments first, so that the window shows the page they ask for
void GlacierAppAdaptor::show(const QStringList& arguments, const QString& activationToken)
{
    // requestActivate() below gives the token to the compositor, which then brings the window to the front
    if (!activationToken.isEmpty()) {
        qputenv("XDG_ACTIVATION_TOKEN", activationToken.toUtf8());
    }
    if (!arguments.isEmpty()) {
        emit m_app->argumentsReceived(arguments);
    }

    QQmlApplicationEngine* engine = GlacierApp::engine(qApp);
    if (engine->rootObjects().isEmpty()) {
        return;
    }
    QQuickWindow* window = qobject_cast<QQuickWindow*>(engine->rootObjects().constFirst());
    if (!window) {
        return;
    }
    // show() of a visible window would make a full screen window normal again
    if (!window->isVisible()) {
        window->show();
    }
    window->raise();
    window->requestActivate();
}
