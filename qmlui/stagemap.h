/*
  Selah
  stagemap.h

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

#ifndef STAGEMAP_H
#define STAGEMAP_H

#include <QSharedPointer>
#include <QVariantList>
#include <QStringList>
#include <QObject>
#include <QColor>
#include <QMutex>
#include <QHash>
#include <QMap>
#include <QSet>

#include "dmxsource.h"
#include "scenevalue.h"

class GenericFader;
class Fixture;
class Doc;

/**
 * The stage map: the rig seen from above, with one mark for each light (or for
 * a few lights that belong together). A person picks marks, or a whole group
 * with one key, and sets their level, colour, beam and aim from one panel.
 *
 * Whatever is set here is a take-over: it sits on top of the running cue, is
 * listed in the tray at the bottom of the console, and is given back by
 * "Give back" here or "Release all" there. Nothing is stored in the show.
 *
 * The map comes from "<show name>.stagemap.json" next to the show (or the only
 * "*.stagemap.json" in that folder). A show without one gets a plain map made
 * from its fixture groups.
 */
class StageMap : public QObject, public DMXSource
{
    Q_OBJECT

    Q_PROPERTY(bool available READ available NOTIFY mapChanged)
    /** True when the map may be opened from the service screen without the PIN */
    Q_PROPERTY(bool openToAll READ openToAll NOTIFY mapChanged)
    Q_PROPERTY(QVariantList captions READ captions NOTIFY mapChanged)

    /** One map per mark: id, label, x, y (0 to 1), shape, count, selected, taken, colour, level */
    Q_PROPERTY(QVariantList marks READ marks NOTIFY marksChanged)
    /** One map per group key: name, count, selected */
    Q_PROPERTY(QVariantList groups READ groups NOTIFY marksChanged)
    /** Names of the places the picked lights can be aimed at */
    Q_PROPERTY(QStringList targets READ targets NOTIFY marksChanged)

    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY marksChanged)
    Q_PROPERTY(QString selectionName READ selectionName NOTIFY marksChanged)
    Q_PROPERTY(int takenCount READ takenCount NOTIFY marksChanged)
    Q_PROPERTY(bool selectionTaken READ selectionTaken NOTIFY marksChanged)

    /** What the picked lights can do */
    Q_PROPERTY(bool canLevel READ canLevel NOTIFY marksChanged)
    Q_PROPERTY(bool canColour READ canColour NOTIFY marksChanged)
    Q_PROPERTY(bool canWhite READ canWhite NOTIFY marksChanged)
    Q_PROPERTY(bool canBeam READ canBeam NOTIFY marksChanged)
    Q_PROPERTY(bool canAim READ canAim NOTIFY marksChanged)

    /** Where the first picked light stands, in percent (-1: nothing to show) */
    Q_PROPERTY(int level READ level NOTIFY valuesChanged)
    Q_PROPERTY(int beam READ beam NOTIFY valuesChanged)

public:
    StageMap(Doc *doc, QObject *parent = nullptr);
    ~StageMap();

    /** Read the map that belongs to $fileName. Everything taken over is given back first */
    void setShowFile(const QString &fileName);

    bool available() const;
    bool openToAll() const;
    QVariantList captions() const;
    QVariantList marks() const;
    QVariantList groups() const;
    QStringList targets() const;
    int selectedCount() const;
    QString selectionName() const;
    int takenCount() const;
    bool selectionTaken() const;
    bool canLevel() const;
    bool canColour() const;
    bool canWhite() const;
    bool canBeam() const;
    bool canAim() const;
    int level() const;
    int beam() const;

    /*********************************************************************
     * Picking
     *********************************************************************/
public:
    /** Pick a mark, or let go of it when it was picked */
    Q_INVOKABLE void tapMark(QString id);

    /** Pick every mark of a group and nothing else; a second touch picks nothing */
    Q_INVOKABLE void tapGroup(QString name);

    Q_INVOKABLE void clearSelection();

    /*********************************************************************
     * Setting: each of these takes the picked lights over from the cue
     *********************************************************************/
public:
    /** 0 to 100 */
    Q_INVOKABLE void setLevel(int percent);

    /** A colour for lights that mix colours ("#rrggbb") */
    Q_INVOKABLE void setColour(QString colour);

    /** "warm", "neutral" or "cool", for lights with a warm and a cool white */
    Q_INVOKABLE void setWhite(QString white);

    /** 0 (narrow) to 100 (wide) */
    Q_INVOKABLE void setBeam(int percent);

    /** Move the aim by steps of the pan and tilt channels */
    Q_INVOKABLE void nudge(int panBy, int tiltBy);

    /** Aim at one of the targets() */
    Q_INVOKABLE void aimAt(QString target);

    /*********************************************************************
     * Giving back
     *********************************************************************/
public:
    /** Give the picked lights back to the cue */
    Q_INVOKABLE void releaseSelection();

    /** Give one mark back (an empty id: everything) */
    Q_INVOKABLE void releaseMark(QString id);

    Q_INVOKABLE void releaseAll();

    /*********************************************************************
     * For "Why is that light on?"
     *********************************************************************/
public:
    /** The lights behind a mark, and the name of the mark */
    QList<quint32> fixturesOfMark(const QString &id) const;
    QString labelOfMark(const QString &id) const;

    /** What the map holds for a light, in words ("level 75%, warm white"), or nothing */
    QString heldSummary(quint32 fixtureId) const;

signals:
    void mapChanged();
    void marksChanged();
    void valuesChanged();

    /*********************************************************************
     * DMXSource
     *********************************************************************/
public:
    void writeDMX(MasterTimer *timer, QList<Universe *> universes) override;

private:
    struct Mark
    {
        QString id;
        QString label;
        QList<quint32> fixtures;
        qreal x = 0.5;
        qreal y = 0.5;
        QString shape;
    };

    struct Group
    {
        QString name;
        QList<quint32> fixtures;
    };

    struct Target
    {
        QString name;
        quint32 function = UINT_MAX;
    };

    /** What the map holds for one light. -1 and an invalid colour mean: left to the cue */
    struct Taken
    {
        int level = -1;
        QColor colour;
        QString white;
        int beam = -1;
        int pan = -1;
        int tilt = -1;

        bool empty() const
        {
            return level < 0 && colour.isValid() == false && white.isEmpty() && beam < 0 && pan < 0 && tilt < 0;
        }
    };

    void clearMap();
    bool readMap(const QString &path);
    void buildDefaultMap();

    QList<quint32> selectedFixtures() const;
    QList<int> marksOfGroup(const Group &group) const;
    bool markTaken(const Mark &mark) const;

    /** What a fixture has: a dimmer of its own, colours to mix, a warm and a cool white, a zoom, pan and tilt */
    struct Abilities
    {
        bool master = false;
        bool colours = false;
        bool warmCool = false;
        bool zoom = false;
        bool aim = false;
    };
    Abilities abilitiesOf(const Fixture *fixture) const;
    Abilities abilitiesOfSelection() const;

    /** The value a channel of a fixture has on its way out, before the grand master */
    int outputValue(quint32 fixtureId, quint32 channel) const;

    QList<SceneValue> valuesFor(quint32 fixtureId, const Taken &taken) const;

    /** Something was set or given back: write it out, tell the tray, tell the screen */
    void changed();

private:
    Doc *m_doc;
    bool m_available;
    bool m_openToAll;
    bool m_fromFile;
    QVariantList m_captions;
    QList<Mark> m_marks;
    QList<Group> m_groups;
    QList<Target> m_targets;

    QSet<QString> m_selected;
    QString m_selectedGroup;
    QHash<quint32, Taken> m_taken;
    QHash<quint32, Taken> m_beforePractice;

    /* handed to the engine */
    mutable QMutex m_mutex;
    QList<SceneValue> m_values;
    bool m_valuesChanged;
    QMap<quint32, QSharedPointer<GenericFader> > m_fadersMap;
    QSet<quint64> m_written;
};

#endif // STAGEMAP_H
