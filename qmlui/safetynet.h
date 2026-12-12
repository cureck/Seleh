/*
  Selah
  safetynet.h

  Modified for Selah (2026): new file.

  The safety net of the console:
  - what has been taken over from the cue (faders, pads, latched keys), in one
    list, with one way to give it all back;
  - Undo for the last touch;
  - looks and positions saved to the show file the moment they are stored,
    with a copy kept and an Undo;
  - a show that was not closed properly is not lost.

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

#ifndef SAFETYNET_H
#define SAFETYNET_H

#include <QElapsedTimer>
#include <QVariantList>
#include <QPointF>
#include <QObject>
#include <QTimer>
#include <QHash>

#include <QSharedPointer>
#include <QMutex>
#include <QMap>

#include "dmxsource.h"
#include "scenevalue.h"

class VirtualConsole;
class VCWidget;
class Scene;
class App;
class Doc;

/** Where every key, fader, pad and cue list of the console stands */
struct ConsoleState
{
    struct Slider { int value = 0; bool overriding = false; };
    struct Pad { bool holding = false; QPointF position; int preset = -1; };
    struct CueList { bool running = false; int index = -1; int armed = -1; };

    QHash<quint32, bool> buttons;
    QHash<quint32, Slider> sliders;
    QHash<quint32, Pad> pads;
    QHash<quint32, CueList> cueLists;
    bool storeArmed = false;
};

class GenericFader;

class SafetyNet : public QObject, public DMXSource
{
    Q_OBJECT

    /** What is taken over from the cue: a list of maps with id, label, kind, held.
     *  "held" entries are masters below full: shown, but not given back by releaseAll */
    Q_PROPERTY(QVariantList takeOvers READ takeOvers NOTIFY takeOversChanged)
    Q_PROPERTY(int takeOverCount READ takeOverCount NOTIFY takeOversChanged)

    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoChanged)
    Q_PROPERTY(QString undoLabel READ undoLabel NOTIFY undoChanged)

    /** Set for a few seconds after a look was saved to the show file */
    Q_PROPERTY(QString savedLabel READ savedLabel NOTIFY savedChanged)
    Q_PROPERTY(QString savedNote READ savedNote NOTIFY savedChanged)

    /** A copy of the show from a session that did not end properly */
    Q_PROPERTY(QString recoveredTime READ recoveredTime NOTIFY recoveredChanged)

    /** Practice: the lights are held as they were and nothing is stored */
    Q_PROPERTY(bool practice READ practice NOTIFY practiceChanged)
    /** True for the moment at the end of Practice in which the console goes back before the lights are let go */
    Q_PROPERTY(bool practiceEnding READ practiceEnding NOTIFY practiceChanged)

public:
    SafetyNet(App *app, Doc *doc, VirtualConsole *vc, QObject *parent = nullptr);
    ~SafetyNet();

    static SafetyNet *instance();

    QVariantList takeOvers() const;
    int takeOverCount() const;
    bool canUndo() const;
    QString undoLabel() const;
    QString savedLabel() const;
    QString savedNote() const;
    QString recoveredTime() const;

    /*********************************************************************
     * Touches
     *********************************************************************/
public:
    /** Called by a console widget just before a person changes it.
     *  Touches that follow each other closely count as one */
    void noteTouch(VCWidget *widget, const QString &what = QString());

    /** Step back the last touch */
    Q_INVOKABLE void undo();

    /** Give back everything taken over from the cue, on every page */
    Q_INVOKABLE void releaseAll();

    /** Give back one take-over */
    Q_INVOKABLE void release(quint32 widgetId);

    /** Take-overs made outside the console widgets (the stage map): maps with id (a text) and label.
     *  They are listed in the tray with the others */
    void setExternalTakeOvers(const QVariantList &items);

    /** Give one of those back (the tray calls this) */
    Q_INVOKABLE void releaseExternal(QString id);

    /** A show has just been opened: what belonged to the one before is forgotten */
    void showOpened();

    /** Read and set the whole console (also used to put it back after Practice) */
    ConsoleState captureState() const;
    void restoreState(const ConsoleState &state);

    /*********************************************************************
     * Looks saved the moment they are stored
     *********************************************************************/
public:
    /** True when a store made from $widget is to be written to the show file at once:
     *  the show has a file, and the person is the keeper of the console (normal start)
     *  or has opened a page that is locked with a PIN */
    bool savesAtOnce(VCWidget *widget) const;
    Q_INVOKABLE bool savesAtOnceById(quint32 widgetId) const;

    /** Before a store: remember the console and the scenes about to change */
    void beginStore(VCWidget *widget, const QList<Scene *> &scenes, quint32 chaserId = UINT_MAX);

    /** After a store: write the changed functions into the show file (a copy is kept),
     *  give back what was just stored and offer Undo for a few seconds.
     *  $keepRunning is a function the store has just filled and that should hold the stage */
    void endStore(const QString &label, const QList<quint32> &changed, const QList<quint32> &added,
                  quint32 keepRunning = UINT_MAX);

    /** Take back the last save: the show file is exactly what it was, and so is the stage */
    Q_INVOKABLE void undoSave();

    /** The banner has been seen long enough */
    Q_INVOKABLE void dismissSaved();

    /*********************************************************************
     * A session that did not end properly
     *********************************************************************/
public:
    /** Called when a show is opened: an autosave copy left next to it means Selah
     *  did not close properly. The copy is moved to "Selah copies" and offered */
    void checkForRecovery(const QString &showFile);

    /** Put the recovered copy in place of the show (the show itself is copied first) and open it */
    Q_INVOKABLE void useRecovered();

    /** Leave the show as saved. The recovered copy stays in "Selah copies" */
    Q_INVOKABLE void dismissRecovered();

    /*********************************************************************
     * Practice
     *
     * While Practice is on, every output of the show keeps sending the picture
     * it had when Practice began: keys, faders and cues can be tried on the
     * console and nothing reaches the stage. Nothing is stored either. When it
     * ends, the console is first put back where it was; the outputs are let go
     * once the signal is the held picture again, so the stage does not move.
     * Left alone for ten minutes, Practice ends by itself.
     *********************************************************************/
public:
    bool practice() const;
    bool practiceEnding() const;

    Q_INVOKABLE void startPractice();
    Q_INVOKABLE void endPractice();

    /** How many outputs are held right now (0 when Practice is off) */
    Q_INVOKABLE int heldOutputs() const;

    /** Called by a console widget before it stores a look. True when the store must not
     *  happen (Practice is on); the person is told why */
    Q_INVOKABLE bool storeBlocked();

signals:
    void practiceChanged();

public:
    /** DMXSource: at the end of Practice, the channels that keep the last value written to them
     *  (colours, beams, positions that nothing running holds) are written back to what they
     *  were when Practice began */
    void writeDMX(MasterTimer *timer, QList<Universe *> universes) override;

private:
    void holdOutputs(bool hold);
    QList<QByteArray> outputPicture() const;
    void checkPracticeRelease();
    /** The channels that differ from the picture taken when Practice began and can be written back */
    QList<SceneValue> practiceLeftovers() const;

private:
    bool m_practice = false;
    bool m_practiceEnding = false;
    ConsoleState m_practiceState;
    QList<QByteArray> m_practicePicture;
    /** the same moment before the grand master, to write channels back from */
    QList<QByteArray> m_practiceBefore;
    bool m_practicePutBackDone = false;

    /* handed to the engine: what to write back, and when to let go of it again */
    QMutex m_putBackMutex;
    QList<SceneValue> m_putBack;
    int m_putBackState = 0;   // 0 nothing, 1 write, 2 written, 3 let go
    QMap<quint32, QSharedPointer<GenericFader> > m_putBackFaders;
    QList<QByteArray> m_practiceLast;
    int m_practiceStable = 0;
    QElapsedTimer m_practiceEndTimer;
    QTimer m_practiceIdle;
    QTimer m_practiceRelease;

    /*********************************************************************
     * The keeper's setup of the service screen
     *********************************************************************/
public:
    /** The pages in $openPages need no PIN, every other page gets $PIN; the change goes into
     *  the show file at once (only the PINs are written). Returns an empty string or what went wrong */
    Q_INVOKABLE QString applyServicePages(QVariantList openPages, QString PIN);

signals:
    /** A person touched the console (every touch, also those that count as one for Undo) */
    void touched();
    /** Whoever holds the take-over $id is to give it back (an empty id: all of them).
     *  "practice:start" and "practice:end" tell the same listeners to remember what they
     *  hold, and to put exactly that back */
    void externalRelease(QString id);
    void takeOversChanged();
    void undoChanged();
    void savedChanged();
    void recoveredChanged();
    /** A cue list has to draw its list of cues again */
    void cuesChanged(quint32 chaserId);
    /** Something could not be done; the text is for the person at the console */
    void notice(QString text);

private slots:
    void refresh();

private:
    QList<VCWidget *> allWidgets() const;
    QString labelFor(VCWidget *widget) const;
    QString copiesFolder() const;
    bool writeFunctionsToFile(const QList<quint32> &changed, const QList<quint32> &added,
                              QByteArray &before, QString &error);
    void pruneCopies(const QString &marker, int keep) const;

private:
    static SafetyNet *s_instance;

    QVariantList m_external;
    App *m_app;
    Doc *m_doc;
    VirtualConsole *m_vc;

    QTimer m_refreshTimer;
    QVariantList m_takeOvers;
    /** Where each master stood when the show was opened: only a master that was
     *  moved since is worth a line in the tray */
    QHash<quint32, int> m_masterBaseline;

    /* Undo */
    struct UndoPoint { ConsoleState state; QString label; };
    QList<UndoPoint> m_undo;
    QElapsedTimer m_sinceTouch;
    bool m_restoring;

    /* The last save */
    struct StoreInfo
    {
        bool active = false;
        ConsoleState console;
        QHash<quint32, QList<SceneValue> > sceneValues;
        quint32 chaserId = UINT_MAX;
        int chaserSteps = 0;
        bool wasModified = false;
        bool atOnce = false;
        quint32 pageWidget = UINT_MAX;
    };
    StoreInfo m_store;

    struct SavedInfo
    {
        bool valid = false;
        QByteArray fileBefore;
        QString showFile;
        StoreInfo store;
        QList<quint32> added;
        bool docWasModified = false;
    };
    SavedInfo m_saved;
    QString m_savedLabel;
    QString m_savedNote;
    QTimer m_savedTimer;

    /* Recovery */
    QString m_recoveredCopy;
    QString m_recoveredTime;
    QString m_recoveredFor;
};

#endif // SAFETYNET_H
