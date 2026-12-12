/*
  Selah
  selftest.h

  Modified for Selah (2026): new file.

  A small test driver that runs inside the application. It reads a list of
  steps from a JSON file, taps and drags on the real window the way a finger
  would, and compares what the universes hold with what the script expects.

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

#ifndef SELFTEST_H
#define SELFTEST_H

#include <QElapsedTimer>
#include <QMap>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointF>

class QQuickItem;
class QQuickWindow;
class App;

class SelfTest : public QObject
{
    Q_OBJECT

public:
    SelfTest(App *app, const QString &scriptFile, QObject *parent = nullptr);

    /** True when the script file was read and holds at least one step */
    bool isValid() const;

public slots:
    /** Run the script. The application exits when it is done:
     *  code 0 when every step passed, 1 otherwise */
    void start();

private slots:
    void runStep();

private:
    /** Run one step. Returns false and fills $error when it fails.
     *  $again is set when the step wants to be retried (wait steps) */
    bool execute(const QJsonObject &step, QString &error, bool &again);
    void finish();

    /* Finding things on screen */
    void collectItems(QQuickItem *root, QList<QQuickItem *> &list) const;
    QList<QQuickItem *> allItems() const;
    bool isOnScreen(QQuickItem *item) const;
    QQuickItem *widgetItem(quint32 id) const;
    QList<QQuickItem *> textItems(const QString &text, bool partOf = false) const;
    QQuickItem *target(const QJsonObject &step, QString &error) const;
    QString describe(const QJsonObject &step) const;

    /* Acting like a finger or a keyboard */
    QPointF pointIn(QQuickItem *item, qreal fx, qreal fy) const;
    QQuickWindow *windowOf(QQuickItem *item) const;
    void sendMouse(QQuickWindow *win, int type, const QPointF &pos, Qt::MouseButton button, Qt::MouseButtons buttons);
    void tap(QQuickWindow *win, const QPointF &pos, Qt::MouseButton button = Qt::LeftButton);
    void drag(QQuickWindow *win, const QPointF &from, const QPointF &to);
    void sendKey(int key, const QString &text = QString());

    /* Reading the signal that would leave */
    int channelValue(quint32 universe, quint32 address) const;
    QList<QByteArray> signalPicture() const;

private:
    App *m_app;
    QJsonArray m_steps;
    QString m_name;
    int m_index;
    int m_failures;
    int m_defaultSettle;
    bool m_keepGoing;
    QElapsedTimer m_stepTimer;
    bool m_waiting;
    /** Pictures of the whole signal, taken by "remember" and compared by "expectSame" */
    QMap<QString, QList<QByteArray> > m_snapshots;
    /** Files kept by "rememberFile" */
    QMap<QString, QByteArray> m_files;

    /* a tap that is being held, and the random taps done so far */
    bool m_holding;
    QQuickWindow *m_holdWindow;
    QPointF m_holdPos;
    int m_randomDone;
    quint32 m_randomState;
};

#endif // SELFTEST_H
