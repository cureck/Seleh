/*
  Selah
  selftest.cpp

  Modified for Selah (2026): new file.

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
*/

#include <QCoreApplication>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonArray>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QScreen>
#include <QFileInfo>
#include <QThread>
#include <QTimer>
#include <QFile>
#include <QDir>

#include <cstdio>

#include "selftest.h"
#include "app.h"
#include "doc.h"
#include "safetynet.h"
#include "fixture.h"
#include "function.h"
#include "universe.h"
#include "inputoutputmap.h"
#include "virtualconsole.h"
#include "vcwidget.h"

namespace
{
    void say(const QString &line)
    {
        fprintf(stdout, "[selftest] %s\n", line.toUtf8().constData());
        fflush(stdout);
    }
}

SelfTest::SelfTest(App *app, const QString &scriptFile, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_name(QFileInfo(scriptFile).completeBaseName())
    , m_index(0)
    , m_failures(0)
    , m_defaultSettle(350)
    , m_keepGoing(false)
    , m_waiting(false)
    , m_holding(false)
    , m_holdWindow(nullptr)
    , m_randomDone(0)
    , m_randomState(1)
{
    QFile file(scriptFile);
    if (file.open(QIODevice::ReadOnly) == false)
    {
        say(QString("cannot read %1").arg(scriptFile));
        return;
    }

    QJsonParseError parseError;
    QJsonDocument json = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError)
    {
        say(QString("%1: %2").arg(scriptFile, parseError.errorString()));
        return;
    }

    if (json.isArray())
    {
        m_steps = json.array();
    }
    else
    {
        QJsonObject root = json.object();
        m_steps = root.value("steps").toArray();
        if (root.contains("name"))
            m_name = root.value("name").toString();
        m_defaultSettle = root.value("settle").toInt(m_defaultSettle);
        m_keepGoing = root.value("keepGoing").toBool(false);
    }
}

bool SelfTest::isValid() const
{
    return m_steps.isEmpty() == false;
}

void SelfTest::start()
{
    if (isValid() == false)
    {
        say("RESULT FAIL no steps to run");
        fflush(stdout);
        ::_Exit(2);
    }

    /* a test screen has no window manager to size the window */
    if (m_app->screen() != nullptr && m_app->size() != m_app->screen()->size())
        m_app->setGeometry(m_app->screen()->geometry());

    say(QString("running %1 (%2 steps)").arg(m_name).arg(m_steps.count()));
    QTimer::singleShot(600, this, &SelfTest::runStep);
}

void SelfTest::runStep()
{
    if (m_index >= m_steps.count())
    {
        finish();
        return;
    }

    QJsonObject step = m_steps.at(m_index).toObject();
    QString error;
    bool again = false;

    if (m_waiting == false)
        m_stepTimer.start();

    bool ok = execute(step, error, again);

    if (again)
    {
        m_waiting = true;
        /* random taps come in bursts with a short breath between them, so that timers and animations run */
        QTimer::singleShot(step.value("do").toString() == "randomTaps" ? 25 : 120, this, &SelfTest::runStep);
        return;
    }
    m_waiting = false;

    if (ok)
    {
        say(QString("ok   %1 %2").arg(m_index + 1, 3).arg(describe(step)));
    }
    else
    {
        if (step.value("optional").toBool(false))
        {
            /* an optional step that cannot be done is passed over */
            say(QString("skip %1 %2: %3").arg(m_index + 1, 3).arg(describe(step), error));
            m_index++;
            QTimer::singleShot(100, this, &SelfTest::runStep);
            return;
        }
        m_failures++;
        say(QString("FAIL %1 %2: %3").arg(m_index + 1, 3).arg(describe(step), error));
        /* a picture of the moment helps to see why */
        m_app->grabWindow().save(QString("fail-step-%1.png").arg(m_index + 1));
        if (m_keepGoing == false)
        {
            finish();
            return;
        }
    }

    m_index++;
    QTimer::singleShot(step.value("after").toInt(m_defaultSettle), this, &SelfTest::runStep);
}

void SelfTest::finish()
{
    say(QString("RESULT %1 %2 steps=%3 run=%4 failures=%5")
            .arg(m_failures ? "FAIL" : "PASS", m_name)
            .arg(m_steps.count()).arg(qMin(m_index + 1, m_steps.count())).arg(m_failures));
    fflush(stdout);
    fflush(stderr);
    /* leave at once: a test run must never stop on a "save first?" question */
    ::_Exit(m_failures ? 1 : 0);
}

QString SelfTest::describe(const QJsonObject &step) const
{
    QString text = step.value("do").toString();
    static const QStringList keys = { "widget", "caption", "object", "text", "key", "index", "fixture", "channel", "universe",
                                      "address", "value", "id", "file", "ms", "count", "page" };
    for (const QString &key : keys)
    {
        if (step.contains(key))
            text += QString(" %1=%2").arg(key, step.value(key).toVariant().toString());
    }
    if (step.contains("note"))
        text += QString("  (%1)").arg(step.value("note").toString());
    return text;
}

/*********************************************************************
 * Finding things on screen
 *********************************************************************/

void SelfTest::collectItems(QQuickItem *root, QList<QQuickItem *> &list) const
{
    if (root == nullptr)
        return;

    list.append(root);
    const QList<QQuickItem *> children = root->childItems();
    for (QQuickItem *child : children)
        collectItems(child, list);
}

QList<QQuickItem *> SelfTest::allItems() const
{
    QList<QQuickItem *> list;
    const QWindowList windows = QGuiApplication::topLevelWindows();
    for (QWindow *window : windows)
    {
        QQuickWindow *quick = qobject_cast<QQuickWindow *>(window);
        if (quick != nullptr && quick->isVisible())
            collectItems(quick->contentItem(), list);
    }
    return list;
}

bool SelfTest::isOnScreen(QQuickItem *item) const
{
    if (item == nullptr || item->window() == nullptr)
        return false;
    if (item->isVisible() == false || item->width() < 1 || item->height() < 1)
        return false;

    for (QQuickItem *it = item; it != nullptr; it = it->parentItem())
    {
        if (it->opacity() <= 0.01)
            return false;
    }

    QPointF centre = item->mapToScene(QPointF(item->width() / 2, item->height() / 2));
    return QRectF(0, 0, item->window()->width(), item->window()->height()).contains(centre);
}

QQuickItem *SelfTest::widgetItem(quint32 id) const
{
    const QList<QQuickItem *> items = allItems();
    for (QQuickItem *item : items)
    {
        QVariant var = item->property("wObj");
        if (var.isValid() == false)
            continue;
        /* a page tab carries a wObj too: it is not a console widget */
        if (item->property("entryText").isValid())
            continue;
        VCWidget *widget = qobject_cast<VCWidget *>(var.value<QObject *>());
        if (widget != nullptr && widget->id() == id && isOnScreen(item))
            return item;
    }
    return nullptr;
}

QList<QQuickItem *> SelfTest::textItems(const QString &text, bool partOf) const
{
    static const char *props[] = { "text", "label", "entryText" };
    QList<QQuickItem *> found;
    const QList<QQuickItem *> items = allItems();
    for (QQuickItem *item : items)
    {
        for (const char *prop : props)
        {
            QVariant var = item->property(prop);
            if (var.isValid() == false || var.typeId() != QMetaType::QString || isOnScreen(item) == false)
                continue;
            /* the whole text, or with "contains" a part of it */
            if (partOf ? var.toString().contains(text) : var.toString().trimmed() == text)
            {
                found.append(item);
                break;
            }
        }
    }
    return found;
}

QQuickItem *SelfTest::target(const QJsonObject &step, QString &error) const
{
    if (step.contains("widget"))
    {
        QQuickItem *item = widgetItem(quint32(step.value("widget").toInt()));
        if (item == nullptr)
            error = QString("widget %1 is not on screen").arg(step.value("widget").toInt());
        return item;
    }

    if (step.contains("caption") || step.contains("object"))
    {
        /* a console widget by its caption, or any item by its object name */
        const QString caption = step.value("caption").toString();
        const QString objectName = step.value("object").toString();
        const QList<QQuickItem *> items = allItems();
        for (QQuickItem *item : items)
        {
            if (isOnScreen(item) == false)
                continue;
            if (objectName.isEmpty() == false)
            {
                if (item->objectName() == objectName)
                    return item;
                continue;
            }
            if (item->property("entryText").isValid())
                continue;
            VCWidget *widget = qobject_cast<VCWidget *>(item->property("wObj").value<QObject *>());
            if (widget != nullptr && widget->caption() == caption)
                return item;
        }
        error = QString("\"%1\" is not on screen").arg(objectName.isEmpty() ? caption : objectName);
        return nullptr;
    }

    if (step.contains("text"))
    {
        QString text = step.value("text").toString();
        QList<QQuickItem *> found = textItems(text, step.value("contains").toBool());
        if (found.isEmpty())
        {
            error = QString("no \"%1\" on screen").arg(text);
            return nullptr;
        }
        /* the last match is the one drawn on top (dialogs come last) */
        int nth = step.value("nth").toInt(found.count() - 1);
        if (nth < 0 || nth >= found.count())
        {
            error = QString("\"%1\" is on screen %2 times, nth=%3 asked").arg(text).arg(found.count()).arg(nth);
            return nullptr;
        }
        return found.at(nth);
    }

    error = "the step names neither a widget nor a text";
    return nullptr;
}

/*********************************************************************
 * Acting like a finger or a keyboard
 *********************************************************************/

QPointF SelfTest::pointIn(QQuickItem *item, qreal fx, qreal fy) const
{
    return item->mapToScene(QPointF(item->width() * fx, item->height() * fy));
}

QQuickWindow *SelfTest::windowOf(QQuickItem *item) const
{
    return item ? item->window() : static_cast<QQuickWindow *>(m_app);
}

void SelfTest::sendMouse(QQuickWindow *win, int type, const QPointF &pos, Qt::MouseButton button, Qt::MouseButtons buttons)
{
    QMouseEvent event(QEvent::Type(type), pos, win->mapToGlobal(pos.toPoint()), button, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(win, &event);
}

void SelfTest::tap(QQuickWindow *win, const QPointF &pos, Qt::MouseButton button)
{
    sendMouse(win, QEvent::MouseMove, pos, Qt::NoButton, Qt::NoButton);
    sendMouse(win, QEvent::MouseButtonPress, pos, button, button);
    QCoreApplication::processEvents();
    sendMouse(win, QEvent::MouseButtonRelease, pos, button, Qt::NoButton);
}

void SelfTest::drag(QQuickWindow *win, const QPointF &from, const QPointF &to)
{
    const int moves = 12;
    sendMouse(win, QEvent::MouseMove, from, Qt::NoButton, Qt::NoButton);
    sendMouse(win, QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    for (int i = 1; i <= moves; i++)
    {
        QPointF pos = from + (to - from) * (qreal(i) / moves);
        sendMouse(win, QEvent::MouseMove, pos, Qt::NoButton, Qt::LeftButton);
        QCoreApplication::processEvents();
    }
    sendMouse(win, QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
}

void SelfTest::sendKey(int key, const QString &text)
{
    QWindow *win = QGuiApplication::focusWindow();
    if (win == nullptr)
        win = m_app;
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(win, &press);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(win, &release);
}

/*********************************************************************
 * Reading the signal that would leave
 *********************************************************************/

int SelfTest::channelValue(quint32 universe, quint32 address) const
{
    QList<Universe *> universes = m_app->doc()->inputOutputMap()->universes();
    if (universe >= quint32(universes.count()))
        return -1;

    const QByteArray *values = universes.at(universe)->postGMValues();
    if (values == nullptr || address >= quint32(values->size()))
        return -1;

    /* A level is set to zero at the start of every tick of the universe and
     * written again a moment later. One look could land in that gap and read a
     * zero that never leaves the building, so look twice and keep the higher */
    int first = uchar(values->at(address));
    QThread::msleep(3);
    int second = uchar(values->at(address));
    return qMax(first, second);
}

QList<QByteArray> SelfTest::signalPicture() const
{
    QList<QByteArray> picture;
    const QList<Universe *> universes = m_app->doc()->inputOutputMap()->universes();
    for (Universe *universe : universes)
        picture.append(QByteArray(*universe->postGMValues()));
    /* twice, a moment apart, keeping the higher value (see channelValue) */
    QThread::msleep(3);
    for (int u = 0; u < universes.count() && u < picture.count(); u++)
    {
        const QByteArray again(*universes.at(u)->postGMValues());
        QByteArray &first = picture[u];
        for (int a = 0; a < qMin(first.size(), again.size()); a++)
        {
            if (uchar(again.at(a)) > uchar(first.at(a)))
                first[a] = again.at(a);
        }
    }
    return picture;
}

/*********************************************************************
 * Steps
 *********************************************************************/

bool SelfTest::execute(const QJsonObject &step, QString &error, bool &again)
{
    const QString action = step.value("do").toString();
    VirtualConsole *vc = m_app->virtualConsole();

    if (action == "note")
        return true;

    if (action == "wait")
    {
        if (m_stepTimer.elapsed() < step.value("ms").toInt(500))
            again = true;
        return true;
    }

    if (action == "waitText")
    {
        bool absent = step.value("absent").toBool(false);
        bool there = textItems(step.value("text").toString(), step.value("contains").toBool()).isEmpty() == false;
        if (there != absent)
            return true;
        if (m_stepTimer.elapsed() < step.value("timeout").toInt(8000))
        {
            again = true;
            return true;
        }
        error = absent ? "still on screen" : "never came on screen";
        return false;
    }

    if (action == "tap")
    {
        Qt::MouseButton button = step.value("button").toString() == "right" ? Qt::RightButton : Qt::LeftButton;
        if (step.contains("x") && step.contains("y"))
        {
            tap(m_app, QPointF(step.value("x").toDouble(), step.value("y").toDouble()), button);
            return true;
        }
        /* "hold": the finger stays down for that many milliseconds */
        const int hold = step.value("hold").toInt(0);
        if (m_holding)
        {
            if (m_stepTimer.elapsed() < hold)
            {
                again = true;
                return true;
            }
            sendMouse(m_holdWindow, QEvent::MouseButtonRelease, m_holdPos, button, Qt::NoButton);
            m_holding = false;
            return true;
        }
        QQuickItem *item = target(step, error);
        if (item == nullptr)
            return false;
        const QPointF pos = pointIn(item, step.value("fx").toDouble(0.5), step.value("fy").toDouble(0.5));
        if (hold > 0)
        {
            m_holdWindow = windowOf(item);
            m_holdPos = pos;
            sendMouse(m_holdWindow, QEvent::MouseMove, pos, Qt::NoButton, Qt::NoButton);
            sendMouse(m_holdWindow, QEvent::MouseButtonPress, pos, button, button);
            m_holding = true;
            again = true;
            return true;
        }
        tap(windowOf(item), pos, button);
        return true;
    }

    /* Taps all over the main window, the same ones on every run ("seed"): what a hand resting on
       the glass, a sleeve or a child would do. What must not have happened is checked by the steps after it */
    if (action == "randomTaps")
    {
        const int count = step.value("count").toInt(1000);
        if (m_randomDone == 0)
            m_randomState = quint32(step.value("seed").toInt(1)) | 1u;

        const qreal width = m_app->width(), height = m_app->height();
        for (int i = 0; i < 50 && m_randomDone < count; i++, m_randomDone++)
        {
            /* a small generator of its own: the same taps on every machine and every Qt */
            m_randomState = m_randomState * 1664525u + 1013904223u;
            const qreal fx = ((m_randomState >> 8) & 0xFFFF) / 65535.0;
            m_randomState = m_randomState * 1664525u + 1013904223u;
            const qreal fy = ((m_randomState >> 8) & 0xFFFF) / 65535.0;
            tap(m_app, QPointF(fx * (width - 1), fy * (height - 1)), Qt::LeftButton);
            QCoreApplication::processEvents();
        }
        if (m_randomDone < count)
        {
            again = true;
            return true;
        }
        m_randomDone = 0;
        return true;
    }

    if (action == "drag")
    {
        QQuickItem *item = target(step, error);
        if (item == nullptr)
            return false;
        QJsonArray from = step.value("from").toArray();
        QJsonArray to = step.value("to").toArray();
        if (from.count() != 2 || to.count() != 2)
        {
            error = "drag needs from [fx, fy] and to [fx, fy]";
            return false;
        }
        drag(windowOf(item), pointIn(item, from.at(0).toDouble(), from.at(1).toDouble()),
             pointIn(item, to.at(0).toDouble(), to.at(1).toDouble()));
        return true;
    }

    if (action == "key")
    {
        static const QHash<QString, int> names = {
            { "Space", Qt::Key_Space }, { "Escape", Qt::Key_Escape }, { "Return", Qt::Key_Return },
            { "Backspace", Qt::Key_Backspace }, { "Tab", Qt::Key_Tab }, { "Up", Qt::Key_Up },
            { "Down", Qt::Key_Down }, { "Left", Qt::Key_Left }, { "Right", Qt::Key_Right }
        };
        QString name = step.value("key").toString();
        if (names.contains(name))
            sendKey(names.value(name), name == "Space" ? QString(" ") : QString());
        else if (name.length() == 1)
            sendKey(name.at(0).toUpper().unicode(), name);
        else
        {
            error = "unknown key";
            return false;
        }
        return true;
    }

    if (action == "type")
    {
        const QString text = step.value("text").toString();
        for (const QChar &ch : text)
            sendKey(ch.toUpper().unicode(), QString(ch));
        return true;
    }

    if (action == "page")
    {
        vc->setSelectedPage(step.value("index").toInt());
        return true;
    }

    if (action == "setPin")
    {
        /* give a page a PIN the way the page properties do */
        if (vc->setPagePIN(step.value("page").toInt(), step.value("current").toString(), step.value("pin").toString()))
            return true;
        error = "the PIN was refused";
        return false;
    }

    if (action == "editMode")
    {
        vc->setEditMode(step.value("value").toBool(true));
        return true;
    }

    if (action == "expectPage")
    {
        if (vc->selectedPage() == step.value("index").toInt())
            return true;
        error = QString("page %1 is selected").arg(vc->selectedPage());
        return false;
    }

    if (action == "expectText")
    {
        bool absent = step.value("absent").toBool(false);
        int count = textItems(step.value("text").toString(), step.value("contains").toBool()).count();
        if (step.contains("count"))
        {
            if (count == step.value("count").toInt())
                return true;
            error = QString("on screen %1 times").arg(count);
            return false;
        }
        if ((count > 0) != absent)
            return true;
        error = absent ? "is on screen" : "is not on screen";
        return false;
    }

    /* Practice: how many outputs of the show are held ("count", or at least "min") */
    if (action == "expectHeld")
    {
        int held = SafetyNet::instance() != nullptr ? SafetyNet::instance()->heldOutputs() : 0;
        bool ok = step.contains("count") ? held == step.value("count").toInt() : held >= step.value("min").toInt(1);
        if (ok)
            return true;
        if (m_stepTimer.elapsed() < step.value("timeout").toInt(1500))
        {
            again = true;
            return true;
        }
        error = QString("%1 output(s) are held").arg(held);
        return false;
    }

    /* an item by its object name is on screen, or ("absent") is not */
    if (action == "expectObject")
    {
        const QString objectName = step.value("object").toString();
        bool absent = step.value("absent").toBool(false);
        bool there = false;
        const QList<QQuickItem *> items = allItems();
        for (QQuickItem *item : items)
        {
            if (item->objectName() == objectName && isOnScreen(item))
            {
                there = true;
                break;
            }
        }
        if (there != absent)
            return true;
        if (m_stepTimer.elapsed() < step.value("timeout").toInt(1500))
        {
            again = true;
            return true;
        }
        error = absent ? "is on screen" : "is not on screen";
        return false;
    }

    if (action == "expectChannel" || action == "expectFixture")
    {
        quint32 universe = quint32(step.value("universe").toInt());
        quint32 address = quint32(step.value("address").toInt());
        if (action == "expectFixture")
        {
            Fixture *fixture = m_app->doc()->fixture(quint32(step.value("fixture").toInt()));
            if (fixture == nullptr)
            {
                error = "no such fixture";
                return false;
            }
            universe = fixture->universe();
            address = fixture->address() + quint32(step.value("channel").toInt());
        }

        int value = channelValue(universe, address);
        bool match;
        if (step.contains("min") || step.contains("max"))
        {
            match = value >= step.value("min").toInt(0) && value <= step.value("max").toInt(255);
        }
        else
        {
            /* "from" names a picture taken by "remember": the value is then counted from there */
            int expected = step.value("value").toInt();
            if (step.contains("from"))
            {
                const QList<QByteArray> then = m_snapshots.value(step.value("from").toString());
                if (int(universe) >= then.count() || int(address) >= then.at(universe).size())
                {
                    error = QString("nothing remembered as \"%1\"").arg(step.value("from").toString());
                    return false;
                }
                expected = qBound(0, int(uchar(then.at(universe).at(address))) + expected, 255);
            }
            match = qAbs(value - expected) <= step.value("tol").toInt(0);
        }

        if (match)
            return true;
        /* fades take time: keep looking until the timeout */
        if (m_stepTimer.elapsed() < step.value("timeout").toInt(2500))
        {
            again = true;
            return true;
        }
        error = QString("universe %1 address %2 is %3").arg(universe + 1).arg(address + 1).arg(value);
        return false;
    }

    if (action == "remember" || action == "expectSame")
    {
        /* "remember" keeps a picture of every channel of every universe;
         * "expectSame" passes when the signal is back to that picture */
        QString name = step.value("name").toString("default");
        QList<QByteArray> now = signalPicture();

        if (action == "remember")
        {
            m_snapshots[name] = now;
            return true;
        }

        /* "only" narrows the comparison to kinds of channels, for example "position,level":
         * position = pan and tilt, level = a dimmer, colour = a colour of a light, other = the rest */
        const QStringList only = step.value("only").toString().split(",", Qt::SkipEmptyParts);
        const QList<QByteArray> then = m_snapshots.value(name);
        QStringList differences;
        QMap<QString, int> perKind;
        int count = 0;
        for (int u = 0; u < qMin(then.count(), now.count()); u++)
        {
            for (int a = 0; a < qMin(then.at(u).size(), now.at(u).size()); a++)
            {
                if (then.at(u).at(a) == now.at(u).at(a))
                    continue;

                QString kind = "other";
                Fixture *fixture = m_app->doc()->fixture(m_app->doc()->fixtureForAddress(quint32((u << 9) | a)));
                const QLCChannel *channel = fixture != nullptr ? fixture->channel(quint32(a) - fixture->address()) : nullptr;
                if (channel != nullptr)
                {
                    if (channel->group() == QLCChannel::Pan || channel->group() == QLCChannel::Tilt)
                        kind = "position";
                    else if (channel->group() == QLCChannel::Intensity)
                        kind = channel->colour() == QLCChannel::NoColour ? "level" : "colour";
                }
                if (only.isEmpty() == false && only.contains(kind) == false)
                    continue;

                perKind[kind]++;
                if (count++ < 6)
                    differences << QString("universe %1 address %2 (%3) was %4, is %5").arg(u + 1).arg(a + 1).arg(kind)
                                       .arg(uchar(then.at(u).at(a))).arg(uchar(now.at(u).at(a)));
            }
        }
        if (count == 0 && then.count() == now.count())
            return true;
        QStringList kinds;
        for (auto it = perKind.constBegin(); it != perKind.constEnd(); ++it)
            kinds << QString("%1 %2").arg(it.value()).arg(it.key());
        differences.prepend(kinds.join(", "));
        if (m_stepTimer.elapsed() < step.value("timeout").toInt(3000))
        {
            again = true;
            return true;
        }
        error = QString("%1 channel(s) differ: %2").arg(count).arg(differences.join("; "));
        return false;
    }

    if (action == "expectFunction")
    {
        Function *function = m_app->doc()->function(quint32(step.value("id").toInt()));
        if (function == nullptr)
        {
            error = "no such function";
            return false;
        }
        bool running = function->isRunning();
        if (running == step.value("running").toBool(true))
            return true;
        if (m_stepTimer.elapsed() < step.value("timeout").toInt(2500))
        {
            again = true;
            return true;
        }
        error = running ? "is running" : "is not running";
        return false;
    }

    if (action == "expectModified")
    {
        if (m_app->doc()->isModified() == step.value("value").toBool(true))
            return true;
        error = m_app->doc()->isModified() ? "the show is marked as changed" : "the show is not marked as changed";
        return false;
    }

    if (action == "expectWindows")
    {
        int count = 0;
        const QWindowList windows = QGuiApplication::topLevelWindows();
        for (QWindow *window : windows)
        {
            if (window->isVisible() && qobject_cast<QQuickWindow *>(window) != nullptr)
                count++;
        }
        if (count == step.value("count").toInt(1))
            return true;
        error = QString("%1 windows are open").arg(count);
        return false;
    }

    if (action == "closeWindows")
    {
        const QWindowList windows = QGuiApplication::topLevelWindows();
        for (QWindow *window : windows)
        {
            if (window != m_app && window->isVisible())
                window->close();
        }
        return true;
    }

    if (action == "rememberFile" || action == "expectFileSame")
    {
        /* keep a file next to the show byte for byte, and later require it to be the same */
        QFile file(QFileInfo(m_app->fileName()).absoluteDir().filePath(step.value("name").toString()));
        if (file.open(QIODevice::ReadOnly) == false)
        {
            error = QString("\"%1\" cannot be read").arg(step.value("name").toString());
            return false;
        }
        const QByteArray content = file.readAll();
        if (action == "rememberFile")
        {
            m_files[step.value("name").toString()] = content;
            return true;
        }
        if (m_files.value(step.value("name").toString()) == content)
            return true;
        error = QString("\"%1\" is not the same as before").arg(step.value("name").toString());
        return false;
    }

    if (action == "expectFile")
    {
        /* a file next to the show whose name matches "name" (wildcards allowed);
         * "contains" lists texts the file has to hold, "lacks" texts it must not */
        QDir dir = QFileInfo(m_app->fileName()).absoluteDir();
        if (step.contains("folder"))
            dir = QDir(dir.filePath(step.value("folder").toString()));
        /* sorted by name: with a date in the name, the last one is the newest */
        const QStringList found = dir.entryList(QStringList() << step.value("name").toString(), QDir::Files, QDir::Name);
        bool absent = step.value("absent").toBool();
        if (step.contains("count"))
        {
            /* how many files match, and nothing more */
            if (found.count() == step.value("count").toInt())
                return true;
            error = QString("%1 file(s) match \"%2\"").arg(found.count()).arg(step.value("name").toString());
            return false;
        }
        if (found.isEmpty())
        {
            if (absent)
                return true;
            error = QString("no file \"%1\" next to the show").arg(step.value("name").toString());
            return false;
        }
        if (absent)
        {
            error = QString("\"%1\" is there and should not be").arg(found.last());
            return false;
        }
        QFile file(dir.filePath(found.last()));
        if (file.open(QIODevice::ReadOnly) == false)
        {
            error = QString("\"%1\" cannot be read").arg(found.last());
            return false;
        }
        QString content = QString::fromUtf8(file.readAll());
        const QJsonArray contains = step.value("contains").toArray();
        for (const QJsonValue &text : contains)
        {
            if (content.contains(text.toString()) == false)
            {
                error = QString("\"%1\" does not hold \"%2\"").arg(found.last(), text.toString());
                return false;
            }
        }
        const QJsonArray lacks = step.value("lacks").toArray();
        for (const QJsonValue &text : lacks)
        {
            if (content.contains(text.toString()))
            {
                error = QString("\"%1\" holds \"%2\" and should not").arg(found.last(), text.toString());
                return false;
            }
        }
        return true;
    }

    if (action == "shot")
    {
        QString file = step.value("file").toString();
        QDir().mkpath(QFileInfo(file).absolutePath());
        if (m_app->grabWindow().save(file))
            return true;
        error = "could not save the picture";
        return false;
    }

    error = "unknown step";
    return false;
}
