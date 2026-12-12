/*
  Selah
  rigcheck.h

  Modified for Selah (2026): new file.

  A rig check: a short list of things only the room can answer. Selah does
  something on the rig (lights a group, moves a light), asks a yes or no
  question about it, and writes the answers into one small report.

  The questions come from a JSON file, "<show name>.rigcheck.json" next to
  the show. A show with no such file is checked fixture group by fixture group.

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

#ifndef RIGCHECK_H
#define RIGCHECK_H

#include <QSharedPointer>
#include <QVariantList>
#include <QJsonObject>
#include <QJsonArray>
#include <QObject>
#include <QMutex>
#include <QTimer>
#include <QHash>
#include <QMap>

#include "dmxsource.h"
#include "scenevalue.h"

class GenericFader;
class SelahStatus;
class App;
class Doc;

class RigCheck : public QObject, public DMXSource
{
    Q_OBJECT

    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY stateChanged)
    Q_PROPERTY(int stepNumber READ stepNumber NOTIFY stateChanged)
    Q_PROPERTY(int stepCount READ stepCount NOTIFY stateChanged)
    Q_PROPERTY(QString title READ title NOTIFY stateChanged)
    Q_PROPERTY(QString question READ question NOTIFY stateChanged)
    Q_PROPERTY(QString hint READ hint NOTIFY stateChanged)
    Q_PROPERTY(QVariantList results READ results NOTIFY stateChanged)
    Q_PROPERTY(QString reportPath READ reportPath NOTIFY stateChanged)
    Q_PROPERTY(bool needsSave READ needsSave NOTIFY stateChanged)

public:
    RigCheck(App *app, Doc *doc, SelahStatus *status, QObject *parent = nullptr);
    ~RigCheck();

    bool available() const;
    bool running() const;
    bool finished() const;
    int stepNumber() const;
    int stepCount() const;
    QString title() const;
    QString question() const;
    QString hint() const;
    QVariantList results() const;
    QString reportPath() const;
    bool needsSave() const;

    /** Look for the questions that belong to the show in $fileName */
    void setShowFile(const QString &fileName);

    /** Start from the first question */
    Q_INVOKABLE void start();

    /** Answer the question on screen with "yes", "no" or "skip" */
    Q_INVOKABLE void answer(QString reply);

    /** Leave the check. What was answered so far is still written to the report */
    Q_INVOKABLE void stop();

    /** Close a finished check */
    Q_INVOKABLE void close();

    /** @reimp */
    void writeDMX(MasterTimer *timer, QList<Universe *> universes) override;

signals:
    void availableChanged();
    void stateChanged();

private:
    QJsonObject currentStep() const;
    bool stepApplies(const QJsonObject &step) const;
    void showStep(int index);
    void leaveStep(const QString &reply);
    void applyActions(const QJsonObject &actions);
    void clearOutput();
    void setArtNetOffset(int offset);
    QList<quint32> fixturesOf(const QJsonObject &spec) const;
    QJsonArray lightSpecs(const QJsonObject &actions) const;
    QList<SceneValue> lightValues(const QJsonObject &actions, bool alternate) const;
    void buildGroupSteps();
    void flipSweep();
    QList<SceneValue> withRestore(QList<SceneValue> values) const;
    void finish();
    QString writeReport() const;

private:
    App *m_app;
    Doc *m_doc;
    SelahStatus *m_status;

    QString m_showFile;
    QString m_checkName;
    QJsonArray m_steps;
    bool m_fromGroups;

    bool m_running;
    bool m_finished;
    int m_index;
    QMap<QString, QString> m_answers;
    QVariantList m_results;
    QString m_reportPath;
    bool m_needsSave;
    /** An answer ended the check: the questions after it depend on it */
    bool m_endedByAnswer;

    /** What the current question holds on stage */
    QMutex m_mutex;
    QList<SceneValue> m_values;
    bool m_valuesChanged;
    bool m_keepFaders;
    uint m_fadeTime;
    QMap<quint32, QSharedPointer<GenericFader> > m_fadersMap;

    /** A question can swing between two states so that a movement is easy to see */
    QTimer m_sweepTimer;
    QList<SceneValue> m_valuesA;
    QList<SceneValue> m_valuesB;
    bool m_sweepPhase;
    /** Where pan and tilt stood when the question came up: fixture/channel -> value */
    QHash<quint64, int> m_baseValues;
    /** Pan and tilt channels a question has moved, and where to put them back.
     *  They are held there until the check ends, then let go */
    QHash<quint64, int> m_restore;
    int m_runCount;

    QList<quint32> m_startedFunctions;
    int m_artNetOffset;
};

#endif // RIGCHECK_H
