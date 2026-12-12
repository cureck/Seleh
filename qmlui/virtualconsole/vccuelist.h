/*
  Q Light Controller Plus
  vccuelist.h

  Copyright (c) Massimo Callegari

  Modified for Selah (2026): a cue can be armed as the next one for GO,
  and a cue list can record the look on stage into its cues.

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

#ifndef VCCUELIST_H
#define VCCUELIST_H

#include <QTimer>

#include "vcwidget.h"

#define KXMLQLCVCCueList                    QStringLiteral("CueList")
#define KXMLQLCVCCueListChaser              QStringLiteral("Chaser")
#define KXMLQLCVCCueListPlaybackLayout      QStringLiteral("PlaybackLayout")
#define KXMLQLCVCCueListNextPrevBehavior    QStringLiteral("NextPrevBehavior")
#define KXMLQLCVCCueListCrossfade           QStringLiteral("Crossfade")
#define KXMLQLCVCCueListNext                QStringLiteral("Next")
#define KXMLQLCVCCueListPrevious            QStringLiteral("Previous")
#define KXMLQLCVCCueListPlayback            QStringLiteral("Playback")
#define KXMLQLCVCCueListStop                QStringLiteral("Stop")
#define KXMLQLCVCCueListSlidersMode         QStringLiteral("SlidersMode")
#define KXMLQLCVCCueListCrossfadeLeft       QStringLiteral("CrossLeft")
#define KXMLQLCVCCueListCrossfadeRight      QStringLiteral("CrossRight")
#define KXMLQLCVCCueListColumnsWidths       QStringLiteral("ColumnsWidths")
#define KXMLQLCVCCueListTapAction           QStringLiteral("TapAction")
#define KXMLQLCVCCueListRecord              QStringLiteral("Record")
#define KXMLQLCVCCueListCards               QStringLiteral("Cards")
#define KXMLQLCVCCueListFitRows             QStringLiteral("FitRows")
#define KXMLQLCVCCueListHoldToStop          QStringLiteral("HoldToStop")
#define KXMLQLCVCCueListSwatch              QStringLiteral("Swatch")

class ListModel;
class Scene;

class VCCueList : public VCWidget
{
    Q_OBJECT

    Q_PROPERTY(quint32 chaserID READ chaserID WRITE setChaserID NOTIFY chaserIDChanged)
    Q_PROPERTY(QVariant stepsList READ stepsList NOTIFY stepsListChanged)

    Q_PROPERTY(QVariantList columnsWidths READ columnsWidths WRITE setColumnsWidths NOTIFY columnsWidthsChanged)

    Q_PROPERTY(NextPrevBehavior nextPrevBehavior READ nextPrevBehavior WRITE setNextPrevBehavior NOTIFY nextPrevBehaviorChanged)
    Q_PROPERTY(PlaybackLayout playbackLayout READ playbackLayout WRITE setPlaybackLayout NOTIFY playbackLayoutChanged)

    Q_PROPERTY(FaderMode sideFaderMode READ sideFaderMode WRITE setSideFaderMode NOTIFY sideFaderModeChanged)
    Q_PROPERTY(int sideFaderLevel READ sideFaderLevel WRITE setSideFaderLevel NOTIFY sideFaderLevelChanged)
    Q_PROPERTY(bool primaryTop READ primaryTop NOTIFY primaryTopChanged)
    Q_PROPERTY(int nextStepIndex READ nextStepIndex NOTIFY nextStepIndexChanged)

    Q_PROPERTY(PlaybackStatus playbackStatus READ playbackStatus NOTIFY playbackStatusChanged)
    Q_PROPERTY(int playbackIndex READ playbackIndex WRITE setPlaybackIndex NOTIFY playbackIndexChanged)

    Q_PROPERTY(TapAction tapAction READ tapAction WRITE setTapAction NOTIFY tapActionChanged)
    Q_PROPERTY(int armedIndex READ armedIndex WRITE setArmedIndex NOTIFY armedIndexChanged)
    Q_PROPERTY(int goIndex READ goIndex NOTIFY goIndexChanged)
    Q_PROPERTY(bool recordEnabled READ recordEnabled WRITE setRecordEnabled NOTIFY recordEnabledChanged)
    Q_PROPERTY(bool showCards READ showCards WRITE setShowCards NOTIFY serviceLookChanged)
    Q_PROPERTY(bool fitRows READ fitRows WRITE setFitRows NOTIFY serviceLookChanged)
    Q_PROPERTY(bool holdToStop READ holdToStop WRITE setHoldToStop NOTIFY serviceLookChanged)
    Q_PROPERTY(int stepsCount READ stepsCount NOTIFY stepsListChanged)

    /*********************************************************************
     * Initialization
     *********************************************************************/
public:
    explicit VCCueList(Doc* doc = nullptr, QObject *parent = nullptr);
    virtual ~VCCueList();

    /** @reimp */
    QString defaultCaption() const override;

    /** @reimp */
    void setupLookAndFeel(qreal pixelDensity, int page) override;

    /** @reimp */
    void render(QQuickView *view, QQuickItem *parent) override;

    /** @reimp */
    QString propertiesResource() const override;

    /** @reimp */
    VCWidget *createCopy(VCWidget *parent) const override;

    /** @reimp */
    void adjustIntensity(qreal val) override;

protected:
    /** @reimp */
    bool copyFrom(const VCWidget* widget) override;

    /*********************************************************************
     * UI settings
     *********************************************************************/
public:
    enum NextPrevBehavior
    {
        DefaultRunFirst = 0,
        RunNext,
        Select,
        Nothing
    };
    Q_ENUM(NextPrevBehavior)

    enum PlaybackLayout
    {
        PlayPauseStop = 0,
        PlayStopPause
    };
    Q_ENUM(PlaybackLayout)

    /** Get/Set the next/previous buttons behaviour */
    NextPrevBehavior nextPrevBehavior() const;
    void setNextPrevBehavior(NextPrevBehavior nextPrev);

    /** Get/Set the playback (play/pause/stop) layout */
    PlaybackLayout playbackLayout() const;
    void setPlaybackLayout(PlaybackLayout layout);

signals:
    void nextPrevBehaviorChanged();
    void playbackLayoutChanged();

private:
    NextPrevBehavior m_nextPrevBehavior;
    PlaybackLayout m_playbackLayout;

    /*************************************************************************
     * Side fader
     *************************************************************************/
public:
    enum FaderMode
    {
        None = 0,
        Crossfade,
        Steps
    };
    Q_ENUM(FaderMode)

    /** Get/Set the side fader mode */
    FaderMode sideFaderMode() const;
    void setSideFaderMode(FaderMode mode);

    /** Convert side fader mode <-> string */
    FaderMode stringToFaderMode(QString modeStr) const;
    QString faderModeToString(FaderMode mode) const;

    /** Get/Set the side fader level */
    int sideFaderLevel() const;
    void setSideFaderLevel(int level);

    bool primaryTop() const;
    int nextStepIndex() const;

protected:
    qreal getPrimaryIntensity() const;
    int getFadeMode() const;
    void stopStepIfNeeded(Chaser *ch);

signals:
    void sideFaderModeChanged();
    void sideFaderLevelChanged();
    void primaryTopChanged();
    void nextStepIndexChanged();

private:
    FaderMode m_slidersMode;
    int m_sideFaderLevel;
    int m_nextStepIndex;
    bool m_primaryTop;

    /*********************************************************************
     * Chaser attachment
     *********************************************************************/
public:
    /* Get/Set the ID of the Chaser attached to this Cue List */
    quint32 chaserID() const;
    Q_INVOKABLE void setChaserID(quint32 fid);

    /** Get the chaser function that is used as cue list steps */
    Chaser *chaser() const;

    /** Return the Chaser step list formatted as explained in m_stepsList */
    QVariant stepsList() const;

    Q_INVOKABLE void addFunctions(QVariantList idsList, int insertIndex = -1);

    Q_INVOKABLE void setStepNote(int index, QString text);

    /** @reimp */
    void notifyFunctionStarting(VCWidget *widget, quint32 fid, qreal fIntensity, bool excludeMonitored) override;

    /** Get/Set the steps list columns widths, expressed as percentages (0-100)
     *  of the available width, so they can be restored regardless of the
     *  actual pixel width of the widget */
    QVariantList columnsWidths() const;
    void setColumnsWidths(QVariantList widths);

private slots:
    void slotFunctionRemoved(quint32 fid);
    void slotFunctionNameChanged(quint32 fid);
    void slotStepChanged(int index);
    void slotStepsListChanged(quint32 fid);

private:
    FunctionParent functionParent() const;

signals:
    void chaserIDChanged(quint32 id);
    void stepsListChanged();
    void columnsWidthsChanged();

private:
    /** The ID of the Chaser attached to this Cue List */
    quint32 m_chaserID;

    /** Reference to a ListModel representing the steps list for the QML UI,
     *  organized as follows:
     *  funcID | isSelected | fadeIn | fadeOut | hold | duration | note
     */
    ListModel *m_stepsList;

    /** Steps list columns widths, as percentages of the available width */
    QVariantList m_columnsWidths;

    /*********************************************************************
     * Playback
     *********************************************************************/
public:
    enum PlaybackStatus
    {
        Stopped = 0,
        Playing,
        Paused
    };
    Q_ENUM(PlaybackStatus)

    enum ProgressStatus
    {
        ProgressIdle,
        ProgressFadeIn,
        ProgressHold,
        ProgressInfinite
    };
    Q_ENUM(ProgressStatus)

    int playbackIndex() const;
    void setPlaybackIndex(int playbackIndex);

    PlaybackStatus playbackStatus() const;

    Q_INVOKABLE void playClicked();
    Q_INVOKABLE void stopClicked();
    Q_INVOKABLE void previousClicked();
    Q_INVOKABLE void nextClicked();
    Q_INVOKABLE void playCurrentStep();

signals:
    void playbackStatusChanged();
    void playbackIndexChanged(int playbackIndex);

private slots:
    /** Slot called whenever a function is started */
    void slotFunctionRunning(quint32 fid);

    /** Slot called whenever a function is stopped */
    void slotFunctionStopped(quint32 fid);

    /** Called when m_runner skips to another step */
    void slotCurrentStepChanged(int stepNumber);

    /** Method to update the playback progress status */
    void slotProgressTimeout();

private:
    /** Get the index of the next item, based on the chaser direction */
    int getNextIndex();

    /** Get the index of the previous item, based on the chaser direction */
    int getPrevIndex();

    /** Get the index of the first item, based on the chaser direction */
    int getFirstIndex();

    /** Get the index of the last item, based on the chaser direction */
    int getLastIndex();

    /** Start the associated Chaser */
    void startChaser(int startIndex = -1);

    /** Stop the associated Chaser */
    void stopChaser();

    /*********************************************************************
     * Selah: cue jump
     *********************************************************************/
public:
    /** What a tap on a cue row does.
     *  TapArm: the cue becomes the next one, and GO fires it.
     *  TapJump: the cue is fired at once.
     *  TapArmDoubleJump: one tap arms the cue, a double tap fires it at once. */
    enum TapAction
    {
        TapArm = 0,
        TapJump,
        TapArmDoubleJump
    };
    Q_ENUM(TapAction)

    TapAction tapAction() const;
    void setTapAction(TapAction action);

    /** The cue armed as the next one, or -1 */
    int armedIndex() const;
    void setArmedIndex(int index);

    /** The cue the GO key fires next, or -1 */
    int goIndex() const;

    /** Called by the UI when a cue row is tapped or double tapped */
    Q_INVOKABLE void stepTapped(int index);
    Q_INVOKABLE void stepDoubleTapped(int index);

    /** Fire the cue at $index, whether the list is running or not */
    Q_INVOKABLE void jumpToStep(int index);

signals:
    void tapActionChanged();
    void armedIndexChanged();
    void goIndexChanged();

private:
    TapAction m_tapAction;
    int m_armedIndex;

    /*********************************************************************
     * Selah: record the look on stage
     *********************************************************************/
public:
    /** Show the record keys (Update cue, New cue, Clear) under the transport */
    bool recordEnabled() const;
    void setRecordEnabled(bool enable);

    /** Name of the Function played by the cue at $index */
    Q_INVOKABLE QString stepName(int index) const;

    /** A name to offer for a new cue */
    Q_INVOKABLE QString suggestedStepName() const;

    /** Empty when the look on stage can be recorded, otherwise the reason
     *  why not, to show to the operator */
    Q_INVOKABLE QString recordBlockReason() const;

    /** Store the look on stage in the running cue. Only the channels the
     *  cue already holds are written. Returns false when nothing was done. */
    Q_INVOKABLE bool updateRunningStep();

    /** Add a cue after the running one (or at the end when the list is
     *  stopped), holding the look on stage. Returns its index, or -1. */
    Q_INVOKABLE int addStepFromOutput(QString name);

    /** Release every key and fader on the same console page, so only the
     *  cue list is left on stage */
    Q_INVOKABLE void clearProgrammer();

    /** Put the list back where it stood: running at $index or stopped, with $armed marked as next */
    void restorePlayback(bool running, int index, int armed);

    /** True when Update cue and New cue write to the show file at once (then no question is asked first) */
    Q_INVOKABLE bool savesAtOnce() const;

public slots:
    /** The cues of $chaserId changed behind this list's back: draw them again */
    void slotCuesChanged(quint32 chaserId);

    /*********************************************************************
     * Selah: the service look of a cue list
     *********************************************************************/
public:
    /** A "Now" and a "Next" card above the list, each with the cue's name, its note
     *  and a few swatches read from the cue itself */
    bool showCards() const;
    void setShowCards(bool enable);

    /** Size the rows so that every cue is on screen at once */
    bool fitRows() const;
    void setFitRows(bool enable);

    /** The stop key has to be held for a second */
    bool holdToStop() const;
    void setHoldToStop(bool enable);

    int stepsCount() const;

    /** What a card shows for the cue at $index: number, name, note and swatches
     *  (a list of maps with name, kind "Level" or "Colour", level 0-100 or -1, colour, known) */
    Q_INVOKABLE QVariantMap stepCard(int index) const;

    /** A swatch on the cards: the level or the colour that a set of fixtures has in a cue */
    struct Swatch
    {
        QString name;
        QString kind;
        QList<quint32> fixtures;
    };

signals:
    void serviceLookChanged();

private:
    bool m_showCards = false;
    bool m_fitRows = false;
    bool m_holdToStop = false;
    QList<Swatch> m_swatches;

signals:
    void recordEnabledChanged();

private:
    /** Copy the live (pre grand master) value of every channel $scene holds
     *  into $scene. Returns the number of values that changed. */
    int captureOutput(Scene *scene);

    bool m_recordEnabled;

private:
    /** Index of the current step being played. -1 when stopped */
    int m_playbackIndex;

    QTimer *m_timer;

    /*********************************************************************
     * External input
     *********************************************************************/
public:
    /** @reimp */
    void updateFeedback() override;

public slots:
    /** @reimp */
    void slotInputValueChanged(quint8 id, uchar value) override;

    /*********************************************************************
     * Load & Save
     *********************************************************************/
public:
    /** @reimp */
    bool loadXML(QXmlStreamReader &root) override;

    /** @reimp */
    bool saveXML(QXmlStreamWriter *doc) const override;
};

#endif
