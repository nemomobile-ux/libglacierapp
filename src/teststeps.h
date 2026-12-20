/*
 * Copyright (C) 2026 Jozef Mlich <jmlich83@gmail.com>
 *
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

#ifndef TESTSTEPS_H
#define TESTSTEPS_H

#include <QElapsedTimer>
#include <QEvent>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QStringList>
#include <QTextStream>
#include <QVariant>

class QQuickItem;
class QQuickWindow;

// Scripted UI test of a Glacier app. GlacierApp::showWindow() starts it when GLACIER_TEST_STEPS names a steps file.
// The steps run one after another; then the app quits with 0, or with 1 at the first failed step.
// Screenshots go to GLACIER_TEST_DIR (default: the current directory). Example:
//   QT_QPA_PLATFORM=offscreen GLACIER_TEST_STEPS=calc.steps GLACIER_TEST_DIR=shots glacier-calc
//
// One step per line; empty lines and lines starting with # are ignored. Expressions are QML expressions evaluated
// in the context of the window's root object, so its ids and properties are visible. __steps.item(NAME) in an
// expression gives the first visible item with this id or objectName, also inside other QML files, e.g.
// expect __steps.item("number").text === "123".
//   wait MS                     wait MS milliseconds
//   waitfor EXPR [TIMEOUT_MS]   wait until EXPR is true; fail after TIMEOUT_MS (default 5000). A number at the end
//                               is the timeout unless an operator stands before it: "count > 5" has none
//   expect EXPR                 fail when EXPR is false; prints the value
//   js EXPR                     evaluate EXPR, e.g. pageStack.push(Qt.resolvedUrl("pages/About.qml"))
//   click NAME                  wait until the item with this id or objectName is visible, then click its center
//   tap X Y                     click at window coordinates
//   hold X Y [MS]               press at window coordinates and release after MS (default 1500), for press and hold
//   drag X1 Y1 X2 Y2            press at X1 Y1, move to X2 Y2 in ten steps, release: a swipe or a slow scroll
//   type TEXT                   send the key presses of TEXT to the focused item
//   key NAME                    send one key: Return, Backspace, Escape, Left, Right, Up or Down
//   shot NAME                   save the window to GLACIER_TEST_DIR/NAME.png
class TestSteps : public QObject {
    Q_OBJECT
public:
    TestSteps(QQuickWindow* window, const QString& stepsFile, const QString& outputDir);

    Q_INVOKABLE QQuickItem* item(const QString& name);

private:
    void runNextStep();
    void runStep(const QString& command, const QString& argument);
    void stepDone();
    void fail(const QString& reason);
    void poll(const QString& command, const QString& argument);
    bool evaluate(const QString& expression, QVariant* value, QString* error);
    bool isTrue(const QVariant& value);
    QString valueText(const QVariant& value);
    QQuickItem* findVisibleItem(QQuickItem* parent, const QString& name);
    void click(const QPointF& position);
    bool readNumbers(const QString& argument, int count, QList<int>* numbers);
    void sendMouse(QEvent::Type type, const QPointF& position, Qt::MouseButtons buttons);
    bool sendKey(int key, const QString& text);

    QQuickWindow* m_window;
    QString m_outputDir;
    QStringList m_lines;
    int m_index = 0;
    QElapsedTimer m_stepTimer;
    QString m_lastError;
    ulong m_timestamp = 0;
    QTextStream m_out;
};

#endif // TESTSTEPS_H
