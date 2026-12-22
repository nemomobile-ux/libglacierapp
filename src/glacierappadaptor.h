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

#ifndef GLACIERAPPADAPTOR_H
#define GLACIERAPPADAPTOR_H

#include <QDBusAbstractAdaptor>
#include <QStringList>

class GlacierApp;

// The D-Bus object of a running application: a second start of the application calls show() with its arguments
class GlacierAppAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "glacier.app")

public:
    explicit GlacierAppAdaptor(GlacierApp* app);

public slots:
    void show(const QStringList& arguments, const QString& activationToken);

private:
    GlacierApp* m_app;
};

#endif // GLACIERAPPADAPTOR_H
