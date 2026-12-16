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

#include "teststeps.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJSEngine>
#include <QJSValue>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>

static const int pollInterval = 50;
static const int defaultTimeout = 5000;

TestSteps::TestSteps(QQuickWindow* window, const QString& stepsFile, const QString& outputDir)
    : QObject(window)
    , m_window(window)
    , m_outputDir(outputDir.isEmpty() ? QDir::currentPath() : outputDir)
    , m_out(stdout)
{
    QFile file(stepsFile);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        // QCoreApplication::exit() works only in a running event loop.
        QTimer::singleShot(0, this, [this, stepsFile]() {
            fail("cannot open " + stepsFile);
        });
        return;
    }
    m_lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    QDir().mkpath(m_outputDir);
    m_out << "test steps: " << stepsFile << ", screenshots in " << m_outputDir << Qt::endl;
    QTimer::singleShot(0, this, &TestSteps::runNextStep);
}

void TestSteps::runNextStep()
{
    while (m_index < m_lines.size()) {
        const QString line = m_lines.at(m_index).trimmed();
        m_index++;
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        m_out << "step " << m_index << ": " << line << Qt::endl;
        const QString command = line.section(QLatin1Char(' '), 0, 0);
        const QString argument = line.section(QLatin1Char(' '), 1).trimmed();
        runStep(command, argument);
        return;
    }
    m_out << "test steps: PASS" << Qt::endl;
    QCoreApplication::exit(0);
}

void TestSteps::runStep(const QString& command, const QString& argument)
{
    QVariant value;
    QString error;
    m_stepTimer.start();
    m_lastError.clear();

    if (command == "wait") {
        QTimer::singleShot(argument.toInt(), this, &TestSteps::stepDone);
    } else if (command == "waitfor" || command == "click") {
        poll(command, argument);
    } else if (command == "expect") {
        if (!evaluate(argument, &value, &error)) {
            fail(error);
        } else if (!isTrue(value)) {
            fail("expected true: " + argument + " is " + valueText(value));
        } else {
            stepDone();
        }
    } else if (command == "js") {
        if (evaluate(argument, &value, &error)) {
            stepDone();
        } else {
            fail(error);
        }
    } else if (command == "tap") {
        bool xOk = false;
        bool yOk = false;
        const int x = argument.section(QLatin1Char(' '), 0, 0).toInt(&xOk);
        const int y = argument.section(QLatin1Char(' '), 1).trimmed().toInt(&yOk);
        if (xOk && yOk) {
            click(QPointF(x, y));
            stepDone();
        } else {
            fail("tap needs X Y");
        }
    } else if (command == "type") {
        for (const QChar character : argument) {
            if (!sendKey(character.toUpper().unicode(), QString(character))) {
                return;
            }
        }
        stepDone();
    } else if (command == "key") {
        int key = 0;
        QString text;
        if (argument == "Return") {
            key = Qt::Key_Return;
            text = "\r";
        } else if (argument == "Backspace") {
            key = Qt::Key_Backspace;
            text = "\b";
        } else if (argument == "Escape") {
            key = Qt::Key_Escape;
            text = "\x1b";
        } else if (argument == "Left") {
            key = Qt::Key_Left;
        } else if (argument == "Right") {
            key = Qt::Key_Right;
        } else if (argument == "Up") {
            key = Qt::Key_Up;
        } else if (argument == "Down") {
            key = Qt::Key_Down;
        }
        if (key == 0) {
            fail("unknown key: " + argument);
        } else if (sendKey(key, text)) {
            stepDone();
        }
    } else if (command == "shot") {
        const QString path = m_outputDir + QLatin1Char('/') + argument + ".png";
        if (m_window->grabWindow().save(path)) {
            m_out << "  saved " << path << Qt::endl;
            stepDone();
        } else {
            fail("cannot save " + path);
        }
    } else {
        fail("unknown step: " + command);
    }
}

void TestSteps::stepDone()
{
    QTimer::singleShot(0, this, &TestSteps::runNextStep);
}

void TestSteps::fail(const QString& reason)
{
    m_out << "  FAILED: " << reason << Qt::endl;
    m_out << "test steps: FAIL" << Qt::endl;
    QCoreApplication::exit(1);
}

// Checks the condition of waitfor or click again every pollInterval until it holds or the timeout runs out.
void TestSteps::poll(const QString& command, const QString& argument)
{
    // A number at the end is the timeout, unless an operator stands before it: "count === 1" has no timeout.
    QString expression = argument;
    int timeout = defaultTimeout;
    bool isNumber = false;
    const int lastNumber = argument.section(QLatin1Char(' '), -1).toInt(&isNumber);
    const QString beforeNumber = argument.section(QLatin1Char(' '), 0, -2).trimmed();
    if (command == "waitfor" && isNumber && !beforeNumber.isEmpty()
        && !QStringLiteral("=<>!+-*/%&|?:,(").contains(beforeNumber.back())) {
        timeout = lastNumber;
        expression = beforeNumber;
    }

    if (command == "click") {
        QQuickItem* item = findVisibleItem(m_window->contentItem(), argument);
        if (item) {
            click(item->mapToScene(QPointF(item->width() / 2, item->height() / 2)));
            stepDone();
            return;
        }
        m_lastError = "no visible item with objectName " + argument;
    } else {
        QVariant value;
        QString error;
        if (evaluate(expression, &value, &error)) {
            if (isTrue(value)) {
                stepDone();
                return;
            }
            m_lastError = expression + " is " + valueText(value);
        } else {
            m_lastError = error;
        }
    }

    if (m_stepTimer.elapsed() > timeout) {
        fail("timeout after " + QString::number(timeout) + " ms: " + m_lastError);
        return;
    }
    QTimer::singleShot(pollInterval, this, [this, command, argument]() {
        poll(command, argument);
    });
}

bool TestSteps::evaluate(const QString& expression, QVariant* value, QString* error)
{
    QObject* root = m_window;
    QQmlExpression qmlExpression(qmlContext(root), root, expression);
    *value = qmlExpression.evaluate();
    if (qmlExpression.hasError()) {
        *error = qmlExpression.error().toString();
        return false;
    }
    return true;
}

// The truth value of JavaScript, so that waitfor and expect accept numbers, strings and objects too.
bool TestSteps::isTrue(const QVariant& value)
{
    return qmlEngine(m_window)->toScriptValue(value).toBool();
}

QString TestSteps::valueText(const QVariant& value)
{
    return qmlEngine(m_window)->toScriptValue(value).toString();
}

QQuickItem* TestSteps::findVisibleItem(QQuickItem* parent, const QString& objectName)
{
    const QList<QQuickItem*> children = parent->childItems();
    for (QQuickItem* child : children) {
        if (!child->isVisible()) {
            continue;
        }
        if (child->objectName() == objectName && child->width() > 0 && child->height() > 0) {
            return child;
        }
        QQuickItem* found = findVisibleItem(child, objectName);
        if (found) {
            return found;
        }
    }
    return nullptr;
}

// A press and a release at position, like QTest::mouseClick(). Each click gets a timestamp one second after the
// previous one, so that two clicks in a row are not taken as a double click.
void TestSteps::click(const QPointF& position)
{
    const QPointF global = m_window->mapToGlobal(position);
    m_timestamp += 1000;
    QMouseEvent press(QEvent::MouseButtonPress, position, position, global, Qt::LeftButton, Qt::LeftButton,
        Qt::NoModifier);
    press.setTimestamp(m_timestamp);
    QCoreApplication::sendEvent(m_window, &press);

    m_timestamp += 50;
    QMouseEvent release(QEvent::MouseButtonRelease, position, position, global, Qt::LeftButton, Qt::NoButton,
        Qt::NoModifier);
    release.setTimestamp(m_timestamp);
    QCoreApplication::sendEvent(m_window, &release);
}

// Sends a key press and release to the window, which passes them to the item with active focus.
bool TestSteps::sendKey(int key, const QString& text)
{
    if (!m_window->activeFocusItem()) {
        fail("no item has active focus");
        return false;
    }
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(m_window, &press);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(m_window, &release);
    return true;
}
