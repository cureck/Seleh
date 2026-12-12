/*
  Selah
  stagemap.cpp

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

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFileInfo>
#include <QDebug>
#include <QFile>
#include <QDir>
#include <cmath>

#include "stagemap.h"
#include "safetynet.h"
#include "inputoutputmap.h"
#include "qlccapability.h"
#include "genericfader.h"
#include "fixturegroup.h"
#include "fadechannel.h"
#include "mastertimer.h"
#include "qlcchannel.h"
#include "universe.h"
#include "fixture.h"
#include "scene.h"
#include "doc.h"

#define KStageMapSuffix QStringLiteral(".stagemap.json")
#define KExternalPrefix QStringLiteral("map:")

/* a short fade, so that a level dragged with a finger does not step */
static const int KFadeTime = 120;

StageMap::StageMap(Doc *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
    , m_available(false)
    , m_openToAll(false)
    , m_fromFile(false)
    , m_valuesChanged(false)
{
    m_doc->masterTimer()->registerDMXSource(this);

    /* the tray at the bottom of the console gives back what the map took over */
    if (SafetyNet::instance() != nullptr)
    {
        connect(SafetyNet::instance(), &SafetyNet::externalRelease, this, [this](QString id)
        {
            if (id.isEmpty())
            {
                releaseAll();
            }
            else if (id.startsWith(KExternalPrefix))
            {
                releaseMark(id.mid(KExternalPrefix.length()));
            }
            else if (id == QStringLiteral("practice:start"))
            {
                /* Practice begins: what the map holds now is what it holds again afterwards */
                m_beforePractice = m_taken;
            }
            else if (id == QStringLiteral("practice:end"))
            {
                m_taken = m_beforePractice;
                m_beforePractice.clear();
                changed();
            }
        });
    }
}

StageMap::~StageMap()
{
    m_doc->masterTimer()->unregisterDMXSource(this);
}

/*********************************************************************
 * The map
 *********************************************************************/

void StageMap::clearMap()
{
    m_marks.clear();
    m_groups.clear();
    m_targets.clear();
    m_captions.clear();
    m_selected.clear();
    m_selectedGroup.clear();
    m_available = false;
    m_openToAll = false;
    m_fromFile = false;
}

void StageMap::setShowFile(const QString &fileName)
{
    /* the lights go back to the show before the map changes under them */
    m_taken.clear();
    clearMap();

    QString source;
    if (fileName.isEmpty() == false)
    {
        QFileInfo show(fileName);
        QString baseName = show.completeBaseName();
        if (baseName.endsWith(".qxw"))
            baseName.chop(4);

        QString beside = show.absoluteDir().filePath(baseName + KStageMapSuffix);
        if (QFile::exists(beside))
        {
            source = beside;
        }
        else
        {
            /* a show that was renamed: one map in the folder, and only one, is taken as its own */
            const QStringList maps = show.absoluteDir().entryList(QStringList() << ("*" + KStageMapSuffix), QDir::Files);
            if (maps.count() == 1)
                source = show.absoluteDir().filePath(maps.first());
        }
    }

    if (source.isEmpty() || readMap(source) == false)
    {
        clearMap();
        buildDefaultMap();
    }

    m_available = m_marks.isEmpty() == false;

    emit mapChanged();
    changed();
}

bool StageMap::readMap(const QString &path)
{
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) == false)
        return false;

    QJsonParseError parseError;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll(), &parseError).object();
    if (parseError.error != QJsonParseError::NoError)
    {
        qWarning() << "[StageMap]" << path << "cannot be read:" << parseError.errorString();
        return false;
    }

    m_openToAll = root.value("open").toBool(false);

    const QJsonArray marks = root.value("marks").toArray();
    for (const QJsonValue &value : marks)
    {
        const QJsonObject object = value.toObject();
        Mark mark;
        mark.id = object.value("id").toString();
        mark.label = object.value("label").toString();
        mark.x = qBound(0.0, object.value("x").toDouble(0.5), 1.0);
        mark.y = qBound(0.0, object.value("y").toDouble(0.5), 1.0);
        mark.shape = object.value("shape").toString("light");
        const QJsonArray fixtures = object.value("fixtures").toArray();
        for (const QJsonValue &id : fixtures)
        {
            /* a light the show does not have is left off the map rather than failing it */
            if (m_doc->fixture(quint32(id.toInt())) != nullptr)
                mark.fixtures << quint32(id.toInt());
        }
        if (mark.id.isEmpty())
            mark.id = QString("m%1").arg(m_marks.count() + 1);
        if (mark.fixtures.isEmpty() == false)
            m_marks << mark;
    }

    const QJsonArray groups = root.value("groups").toArray();
    for (const QJsonValue &value : groups)
    {
        const QJsonObject object = value.toObject();
        Group group;
        group.name = object.value("name").toString();
        const QJsonArray fixtures = object.value("fixtures").toArray();
        for (const QJsonValue &id : fixtures)
            group.fixtures << quint32(id.toInt());
        if (group.name.isEmpty() == false && marksOfGroup(group).isEmpty() == false)
            m_groups << group;
    }

    const QJsonArray targets = root.value("targets").toArray();
    for (const QJsonValue &value : targets)
    {
        const QJsonObject object = value.toObject();
        Target target;
        target.function = quint32(object.value("function").toInt(-1));
        target.name = object.value("name").toString();
        Function *function = m_doc->function(target.function);
        if (qobject_cast<Scene *>(function) == nullptr)
            continue;
        if (target.name.isEmpty())
            target.name = function->name();
        m_targets << target;
    }

    const QJsonArray captions = root.value("captions").toArray();
    for (const QJsonValue &value : captions)
    {
        const QJsonObject object = value.toObject();
        QVariantMap caption;
        caption["text"] = object.value("text").toString();
        caption["x"] = qBound(0.0, object.value("x").toDouble(0.5), 1.0);
        caption["y"] = qBound(0.0, object.value("y").toDouble(0.5), 1.0);
        m_captions << caption;
    }

    m_fromFile = true;
    return m_marks.isEmpty() == false;
}

void StageMap::buildDefaultMap()
{
    /* no map was drawn for this show: one row for each fixture group, a mark for each light.
     * A light sits in the row of the first group that has it */
    QSet<quint32> placed;
    QList<QList<quint32> > rows;
    QStringList names;

    const QList<FixtureGroup *> groups = m_doc->fixtureGroups();
    for (FixtureGroup *fixtureGroup : groups)
    {
        QList<quint32> row;
        const QList<quint32> list = fixtureGroup->fixtureList();
        for (quint32 id : list)
        {
            if (placed.contains(id) || m_doc->fixture(id) == nullptr)
                continue;
            placed << id;
            row << id;
        }

        Group group;
        group.name = fixtureGroup->name();
        group.fixtures = list;
        if (list.isEmpty() == false)
            m_groups << group;

        if (row.isEmpty() == false)
        {
            rows << row;
            names << fixtureGroup->name();
        }
    }

    QList<quint32> rest;
    const QList<Fixture *> fixtures = m_doc->fixtures();
    for (Fixture *fixture : fixtures)
    {
        if (placed.contains(fixture->id()) == false)
            rest << fixture->id();
    }
    if (rest.isEmpty() == false)
    {
        rows << rest;
        names << tr("Other lights");
    }

    /* a long row is broken into lines of twelve */
    QList<QList<quint32> > lines;
    QStringList lineNames;
    for (int r = 0; r < rows.count(); r++)
    {
        for (int from = 0; from < rows.at(r).count(); from += 12)
        {
            lines << rows.at(r).mid(from, 12);
            lineNames << (from == 0 ? names.at(r) : QString());
        }
    }

    for (int l = 0; l < lines.count(); l++)
    {
        qreal y = (l + 0.6) / (lines.count() + 0.2);
        if (lineNames.at(l).isEmpty() == false)
        {
            QVariantMap caption;
            caption["text"] = lineNames.at(l);
            caption["x"] = 0.5;
            caption["y"] = qMax(0.0, y - 0.45 / (lines.count() + 0.2));
            m_captions << caption;
        }
        const QList<quint32> &line = lines.at(l);
        for (int i = 0; i < line.count(); i++)
        {
            Fixture *fixture = m_doc->fixture(line.at(i));
            Mark mark;
            mark.id = QString("f%1").arg(line.at(i));
            mark.label = fixture->name();
            mark.fixtures << line.at(i);
            mark.x = (i + 1.0) / (line.count() + 1.0);
            mark.y = y;
            mark.shape = "light";
            m_marks << mark;
        }
    }
}

bool StageMap::available() const
{
    return m_available;
}

bool StageMap::openToAll() const
{
    return m_openToAll;
}

QVariantList StageMap::captions() const
{
    return m_captions;
}

/*********************************************************************
 * What the screen shows
 *********************************************************************/

bool StageMap::markTaken(const Mark &mark) const
{
    for (quint32 id : mark.fixtures)
    {
        if (m_taken.contains(id))
            return true;
    }
    return false;
}

QVariantList StageMap::marks() const
{
    QVariantList list;
    for (const Mark &mark : m_marks)
    {
        QVariantMap entry;
        entry["id"] = mark.id;
        entry["label"] = mark.label;
        entry["x"] = mark.x;
        entry["y"] = mark.y;
        entry["shape"] = mark.shape;
        entry["count"] = mark.fixtures.count();
        entry["selected"] = m_selected.contains(mark.id);

        /* what the map holds for the mark, taken from its first light that is held */
        bool taken = false;
        int level = -1;
        QString colour;
        for (quint32 id : mark.fixtures)
        {
            if (m_taken.contains(id) == false)
                continue;
            const Taken &held = m_taken[id];
            taken = true;
            if (level < 0)
                level = held.level;
            if (colour.isEmpty() && held.colour.isValid())
                colour = held.colour.name();
            if (colour.isEmpty() && held.white.isEmpty() == false)
                colour = held.white == "warm" ? "#FFC98A" : (held.white == "cool" ? "#CFE4FF" : "#FFF1DC");
        }
        entry["taken"] = taken;
        entry["level"] = level;
        entry["colour"] = colour;
        list << entry;
    }
    return list;
}

QList<int> StageMap::marksOfGroup(const Group &group) const
{
    QList<int> list;
    for (int i = 0; i < m_marks.count(); i++)
    {
        for (quint32 id : m_marks.at(i).fixtures)
        {
            if (group.fixtures.contains(id))
            {
                list << i;
                break;
            }
        }
    }
    return list;
}

QVariantList StageMap::groups() const
{
    QVariantList list;
    for (const Group &group : m_groups)
    {
        QVariantMap entry;
        entry["name"] = group.name;
        entry["count"] = group.fixtures.count();
        entry["selected"] = m_selectedGroup == group.name;
        list << entry;
    }
    return list;
}

QList<quint32> StageMap::selectedFixtures() const
{
    QList<quint32> list;
    for (const Mark &mark : m_marks)
    {
        if (m_selected.contains(mark.id) == false)
            continue;
        for (quint32 id : mark.fixtures)
        {
            /* a group key picks the lights of the group, not their neighbours on a shared mark */
            if (m_selectedGroup.isEmpty() == false)
            {
                bool inGroup = false;
                for (const Group &group : m_groups)
                {
                    if (group.name == m_selectedGroup && group.fixtures.contains(id))
                        inGroup = true;
                }
                if (inGroup == false)
                    continue;
            }
            if (list.contains(id) == false)
                list << id;
        }
    }
    return list;
}

int StageMap::selectedCount() const
{
    return selectedFixtures().count();
}

QString StageMap::selectionName() const
{
    if (m_selectedGroup.isEmpty() == false)
        return m_selectedGroup;

    QStringList labels;
    for (const Mark &mark : m_marks)
    {
        if (m_selected.contains(mark.id))
            labels << mark.label;
    }
    if (labels.isEmpty())
        return QString();
    if (labels.count() <= 3)
        return labels.join(", ");
    return tr("%1 marks").arg(labels.count());
}

int StageMap::takenCount() const
{
    int count = 0;
    for (const Mark &mark : m_marks)
    {
        if (markTaken(mark))
            count++;
    }
    return count;
}

bool StageMap::selectionTaken() const
{
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
    {
        if (m_taken.contains(id))
            return true;
    }
    return false;
}

QStringList StageMap::targets() const
{
    QStringList names;
    const QList<quint32> fixtures = selectedFixtures();
    if (fixtures.isEmpty())
        return names;

    for (const Target &target : m_targets)
    {
        Scene *scene = qobject_cast<Scene *>(m_doc->function(target.function));
        if (scene == nullptr)
            continue;
        const QList<SceneValue> values = scene->values();
        for (const SceneValue &scv : values)
        {
            if (fixtures.contains(scv.fxi))
            {
                /* two places of the same name (a "Home" for each kind of light) are one key */
                if (names.contains(target.name) == false)
                    names << target.name;
                break;
            }
        }
    }
    return names;
}

/*********************************************************************
 * What the lights can do
 *********************************************************************/

StageMap::Abilities StageMap::abilitiesOf(const Fixture *fixture) const
{
    Abilities abilities;
    if (fixture == nullptr)
        return abilities;

    bool warm = false, cool = false;
    for (quint32 ch = 0; ch < fixture->channels(); ch++)
    {
        const QLCChannel *channel = fixture->channel(ch);
        if (channel == nullptr || channel->controlByte() != QLCChannel::MSB)
            continue;

        switch (channel->group())
        {
            case QLCChannel::Intensity:
                switch (channel->colour())
                {
                    case QLCChannel::NoColour: abilities.master = true; break;
                    case QLCChannel::Red:
                    case QLCChannel::Green:
                    case QLCChannel::Blue: abilities.colours = true; break;
                    case QLCChannel::White:
                        if (channel->name().contains("warm", Qt::CaseInsensitive))
                            warm = true;
                        if (channel->name().contains("cool", Qt::CaseInsensitive) ||
                            channel->name().contains("cold", Qt::CaseInsensitive))
                            cool = true;
                    break;
                    default: break;
                }
            break;
            case QLCChannel::Pan:
            case QLCChannel::Tilt:
                abilities.aim = true;
            break;
            case QLCChannel::Beam:
                if (channel->preset() == QLCChannel::BeamZoomSmallBig || channel->preset() == QLCChannel::BeamZoomBigSmall)
                    abilities.zoom = true;
            break;
            default:
            break;
        }
    }
    abilities.warmCool = warm && cool;
    return abilities;
}

StageMap::Abilities StageMap::abilitiesOfSelection() const
{
    Abilities all;
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
    {
        Abilities one = abilitiesOf(m_doc->fixture(id));
        all.master |= one.master;
        all.colours |= one.colours;
        all.warmCool |= one.warmCool;
        all.zoom |= one.zoom;
        all.aim |= one.aim;
    }
    return all;
}

bool StageMap::canLevel() const
{
    Abilities abilities = abilitiesOfSelection();
    return abilities.master || abilities.colours || abilities.warmCool;
}

bool StageMap::canColour() const
{
    return abilitiesOfSelection().colours;
}

bool StageMap::canWhite() const
{
    return abilitiesOfSelection().warmCool;
}

bool StageMap::canBeam() const
{
    return abilitiesOfSelection().zoom;
}

bool StageMap::canAim() const
{
    return abilitiesOfSelection().aim;
}

int StageMap::outputValue(quint32 fixtureId, quint32 channel) const
{
    Fixture *fixture = m_doc->fixture(fixtureId);
    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    if (fixture == nullptr || fixture->universe() >= quint32(universes.count()))
        return 0;
    return uchar(universes.at(fixture->universe())->preGMValue(fixture->address() + channel));
}

int StageMap::level() const
{
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
    {
        if (m_taken.contains(id) && m_taken[id].level >= 0)
            return m_taken[id].level;

        /* not held by the map: where the cue has it, read from the first channel that says how bright */
        Fixture *fixture = m_doc->fixture(id);
        Abilities abilities = abilitiesOf(fixture);
        int best = -1;
        for (quint32 ch = 0; fixture != nullptr && ch < fixture->channels(); ch++)
        {
            const QLCChannel *channel = fixture->channel(ch);
            if (channel == nullptr || channel->group() != QLCChannel::Intensity || channel->controlByte() != QLCChannel::MSB)
                continue;
            if (abilities.master)
            {
                if (channel->colour() == QLCChannel::NoColour)
                    return qRound(outputValue(id, ch) * 100.0 / 255.0);
            }
            else
            {
                best = qMax(best, outputValue(id, ch));
            }
        }
        if (best >= 0)
            return qRound(best * 100.0 / 255.0);
    }
    return -1;
}

int StageMap::beam() const
{
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
    {
        if (m_taken.contains(id) && m_taken[id].beam >= 0)
            return m_taken[id].beam;

        Fixture *fixture = m_doc->fixture(id);
        for (quint32 ch = 0; fixture != nullptr && ch < fixture->channels(); ch++)
        {
            const QLCChannel *channel = fixture->channel(ch);
            if (channel == nullptr || channel->group() != QLCChannel::Beam)
                continue;
            if (channel->preset() == QLCChannel::BeamZoomSmallBig)
                return qRound(outputValue(id, ch) * 100.0 / 255.0);
            if (channel->preset() == QLCChannel::BeamZoomBigSmall)
                return 100 - qRound(outputValue(id, ch) * 100.0 / 255.0);
        }
    }
    return -1;
}

/*********************************************************************
 * Picking
 *********************************************************************/

void StageMap::tapMark(QString id)
{
    /* a mark touched after a group key starts a hand-picked set from that group */
    m_selectedGroup.clear();
    if (m_selected.contains(id))
        m_selected.remove(id);
    else
        m_selected.insert(id);
    emit marksChanged();
    emit valuesChanged();
}

void StageMap::tapGroup(QString name)
{
    bool again = m_selectedGroup == name;
    m_selected.clear();
    m_selectedGroup.clear();

    if (again == false)
    {
        for (const Group &group : m_groups)
        {
            if (group.name != name)
                continue;
            const QList<int> indices = marksOfGroup(group);
            for (int index : indices)
                m_selected.insert(m_marks.at(index).id);
            m_selectedGroup = name;
        }
    }
    emit marksChanged();
    emit valuesChanged();
}

void StageMap::clearSelection()
{
    m_selected.clear();
    m_selectedGroup.clear();
    emit marksChanged();
    emit valuesChanged();
}

/*********************************************************************
 * Setting
 *********************************************************************/

void StageMap::setLevel(int percent)
{
    percent = qBound(0, percent, 100);
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
    {
        Abilities abilities = abilitiesOf(m_doc->fixture(id));
        if (abilities.master || abilities.colours || abilities.warmCool)
            m_taken[id].level = percent;
    }
    changed();
}

void StageMap::setColour(QString colour)
{
    QColor value(colour);
    if (value.isValid() == false)
        return;
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
    {
        if (abilitiesOf(m_doc->fixture(id)).colours)
        {
            m_taken[id].colour = value;
            m_taken[id].white.clear();
        }
    }
    changed();
}

void StageMap::setWhite(QString white)
{
    if (white != "warm" && white != "neutral" && white != "cool")
        return;
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
    {
        if (abilitiesOf(m_doc->fixture(id)).warmCool)
        {
            m_taken[id].white = white;
            m_taken[id].colour = QColor();
        }
    }
    changed();
}

void StageMap::setBeam(int percent)
{
    percent = qBound(0, percent, 100);
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
    {
        if (abilitiesOf(m_doc->fixture(id)).zoom)
            m_taken[id].beam = percent;
    }
    changed();
}

void StageMap::nudge(int panBy, int tiltBy)
{
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
    {
        Fixture *fixture = m_doc->fixture(id);
        if (abilitiesOf(fixture).aim == false)
            continue;

        /* from where the light points now: where the map holds it, or where the cue has it */
        Taken &held = m_taken[id];
        for (quint32 ch = 0; ch < fixture->channels(); ch++)
        {
            const QLCChannel *channel = fixture->channel(ch);
            if (channel == nullptr || channel->controlByte() != QLCChannel::MSB)
                continue;
            if (channel->group() == QLCChannel::Pan)
            {
                int from = held.pan >= 0 ? held.pan : outputValue(id, ch);
                held.pan = qBound(0, from + panBy, 255);
            }
            else if (channel->group() == QLCChannel::Tilt)
            {
                int from = held.tilt >= 0 ? held.tilt : outputValue(id, ch);
                held.tilt = qBound(0, from + tiltBy, 255);
            }
        }
    }
    changed();
}

void StageMap::aimAt(QString name)
{
    const QList<quint32> fixtures = selectedFixtures();
    for (const Target &target : m_targets)
    {
        if (target.name != name)
            continue;
        Scene *scene = qobject_cast<Scene *>(m_doc->function(target.function));
        if (scene == nullptr)
            continue;

        const QList<SceneValue> values = scene->values();
        for (const SceneValue &scv : values)
        {
            Fixture *fixture = m_doc->fixture(scv.fxi);
            if (fixture == nullptr || fixtures.contains(scv.fxi) == false)
                continue;
            const QLCChannel *channel = fixture->channel(scv.channel);
            if (channel == nullptr || channel->controlByte() != QLCChannel::MSB)
                continue;
            if (channel->group() == QLCChannel::Pan)
                m_taken[scv.fxi].pan = scv.value;
            else if (channel->group() == QLCChannel::Tilt)
                m_taken[scv.fxi].tilt = scv.value;
        }
    }

    /* a light the place is not stored for is not held for nothing */
    for (quint32 id : fixtures)
    {
        if (m_taken.contains(id) && m_taken[id].empty())
            m_taken.remove(id);
    }
    changed();
}

/*********************************************************************
 * Giving back
 *********************************************************************/

void StageMap::releaseSelection()
{
    const QList<quint32> fixtures = selectedFixtures();
    for (quint32 id : fixtures)
        m_taken.remove(id);
    changed();
}

void StageMap::releaseMark(QString id)
{
    if (id.isEmpty())
    {
        releaseAll();
        return;
    }
    for (const Mark &mark : m_marks)
    {
        if (mark.id != id)
            continue;
        for (quint32 fixture : mark.fixtures)
            m_taken.remove(fixture);
    }
    changed();
}

void StageMap::releaseAll()
{
    if (m_taken.isEmpty())
        return;
    m_taken.clear();
    changed();
}

/*********************************************************************
 * For "Why is that light on?"
 *********************************************************************/

QList<quint32> StageMap::fixturesOfMark(const QString &id) const
{
    for (const Mark &mark : m_marks)
    {
        if (mark.id == id)
            return mark.fixtures;
    }
    return QList<quint32>();
}

QString StageMap::labelOfMark(const QString &id) const
{
    for (const Mark &mark : m_marks)
    {
        if (mark.id == id)
            return mark.label;
    }
    return QString();
}

QString StageMap::heldSummary(quint32 fixtureId) const
{
    if (m_taken.contains(fixtureId) == false)
        return QString();

    const Taken &held = m_taken[fixtureId];
    QStringList parts;
    if (held.level >= 0)
        parts << tr("level %1%").arg(held.level);
    if (held.colour.isValid())
        parts << tr("a colour");
    if (held.white.isEmpty() == false)
        parts << (held.white == "warm" ? tr("warm white") : (held.white == "cool" ? tr("cool white") : tr("neutral white")));
    if (held.beam >= 0)
        parts << tr("beam %1%").arg(held.beam);
    if (held.pan >= 0 || held.tilt >= 0)
        parts << tr("its aim");
    return parts.join(", ");
}

/*********************************************************************
 * To the lights
 *********************************************************************/

QList<SceneValue> StageMap::valuesFor(quint32 fixtureId, const Taken &taken) const
{
    QList<SceneValue> values;
    Fixture *fixture = m_doc->fixture(fixtureId);
    if (fixture == nullptr)
        return values;

    Abilities abilities = abilitiesOf(fixture);

    /* a light with no dimmer of its own is dimmed through its colours: with a level and no
     * colour set here, it is lit in white (or in a neutral white) */
    bool colourThroughLevel = abilities.master == false && taken.level >= 0;
    QColor colour = taken.colour;
    QString white = taken.white;
    if (colourThroughLevel && colour.isValid() == false && white.isEmpty())
    {
        if (abilities.colours)
            colour = QColor(255, 255, 255);
        else if (abilities.warmCool)
            white = "neutral";
    }
    qreal scale = colourThroughLevel ? taken.level / 100.0 : 1.0;

    for (quint32 ch = 0; ch < fixture->channels(); ch++)
    {
        const QLCChannel *channel = fixture->channel(ch);
        if (channel == nullptr || channel->controlByte() != QLCChannel::MSB)
            continue;

        int value = -1;
        switch (channel->group())
        {
            case QLCChannel::Intensity:
                switch (channel->colour())
                {
                    case QLCChannel::NoColour:
                        if (taken.level >= 0)
                            value = qRound(taken.level * 255.0 / 100.0);
                    break;
                    case QLCChannel::Red:
                        if (colour.isValid())
                            value = qRound(colour.red() * scale);
                    break;
                    case QLCChannel::Green:
                        if (colour.isValid())
                            value = qRound(colour.green() * scale);
                    break;
                    case QLCChannel::Blue:
                        if (colour.isValid())
                            value = qRound(colour.blue() * scale);
                    break;
                    case QLCChannel::White:
                        if (white.isEmpty() == false && abilities.warmCool)
                        {
                            bool isWarm = channel->name().contains("warm", Qt::CaseInsensitive);
                            bool isCool = channel->name().contains("cool", Qt::CaseInsensitive) ||
                                          channel->name().contains("cold", Qt::CaseInsensitive);
                            if (isWarm)
                                value = qRound((white == "cool" ? 0 : 255) * scale);
                            else if (isCool)
                                value = qRound((white == "warm" ? 0 : 255) * scale);
                        }
                        else if (colour.isValid())
                        {
                            /* the white emitter adds what the three colours have in common */
                            value = qRound(qMin(colour.red(), qMin(colour.green(), colour.blue())) * scale);
                        }
                    break;
                    default:
                        /* amber, lime and the like stay out of a colour chosen here */
                        if (colour.isValid())
                            value = 0;
                    break;
                }
            break;
            case QLCChannel::Pan:
                if (taken.pan >= 0)
                    value = taken.pan;
            break;
            case QLCChannel::Tilt:
                if (taken.tilt >= 0)
                    value = taken.tilt;
            break;
            case QLCChannel::Beam:
                if (taken.beam >= 0)
                {
                    if (channel->preset() == QLCChannel::BeamZoomSmallBig)
                        value = qRound(taken.beam * 255.0 / 100.0);
                    else if (channel->preset() == QLCChannel::BeamZoomBigSmall)
                        value = 255 - qRound(taken.beam * 255.0 / 100.0);
                }
            break;
            case QLCChannel::Shutter:
                /* a light that is turned up here must not stay dark behind a closed shutter */
                if (taken.level > 0)
                {
                    const QList<QLCCapability *> capabilities = channel->capabilities();
                    for (QLCCapability *capability : capabilities)
                    {
                        if (capability->preset() == QLCCapability::ShutterOpen)
                        {
                            value = capability->middle();
                            break;
                        }
                    }
                }
            break;
            default:
            break;
        }

        if (value >= 0)
            values.append(SceneValue(fixtureId, ch, uchar(qBound(0, value, 255))));
    }

    return values;
}

void StageMap::changed()
{
    /* a light that holds nothing any more is not held */
    for (auto it = m_taken.begin(); it != m_taken.end(); )
    {
        if (it.value().empty() || m_doc->fixture(it.key()) == nullptr)
            it = m_taken.erase(it);
        else
            ++it;
    }

    QList<SceneValue> values;
    for (auto it = m_taken.constBegin(); it != m_taken.constEnd(); ++it)
        values.append(valuesFor(it.key(), it.value()));

    {
        QMutexLocker locker(&m_mutex);
        m_values = values;
        m_valuesChanged = true;
    }

    /* the tray lists one line for each mark that is held */
    if (SafetyNet::instance() != nullptr)
    {
        QVariantList items;
        for (const Mark &mark : m_marks)
        {
            if (markTaken(mark) == false)
                continue;
            QVariantMap item;
            item["id"] = KExternalPrefix + mark.id;
            item["label"] = tr("Stage map: %1").arg(mark.label);
            items << item;
        }
        SafetyNet::instance()->setExternalTakeOvers(items);
    }

    emit marksChanged();
    emit valuesChanged();
}

void StageMap::writeDMX(MasterTimer *timer, QList<Universe *> universes)
{
    Q_UNUSED(timer)

    QMutexLocker locker(&m_mutex);
    if (m_valuesChanged == false)
        return;
    m_valuesChanged = false;

    QSet<quint64> wanted;
    for (const SceneValue &scv : std::as_const(m_values))
    {
        Fixture *fixture = m_doc->fixture(scv.fxi);
        if (fixture == nullptr)
            continue;

        quint32 universe = fixture->universe();
        if (universe >= quint32(universes.count()))
            continue;

        QSharedPointer<GenericFader> fader = m_fadersMap.value(universe, QSharedPointer<GenericFader>());
        if (fader.isNull())
        {
            fader = universes[universe]->requestFader(Universe::Override);
            m_fadersMap[universe] = fader;
        }

        FadeChannel *fc = fader->getChannelFader(m_doc, universes[universe], scv.fxi, scv.channel);
        if (fc->universe() == Universe::invalid())
        {
            fader->remove(fc);
            continue;
        }

        wanted << ((quint64(scv.fxi) << 32) | scv.channel);

        /* on top of whatever cue or key is running, until it is given back */
        if (fc->target() == scv.value && fc->flags() & FadeChannel::Override)
            continue;
        fc->addFlag(FadeChannel::Override);
        fc->setStart(fc->current());
        fc->setTarget(scv.value);
        fc->setFadeTime(KFadeTime);
        fc->setReady(false);
        fc->setElapsed(0);
    }

    /* what is no longer held goes back to the cue */
    for (quint64 key : std::as_const(m_written))
    {
        if (wanted.contains(key))
            continue;
        quint32 fixtureId = quint32(key >> 32);
        quint32 channel = quint32(key & 0xFFFFFFFF);
        Fixture *fixture = m_doc->fixture(fixtureId);
        if (fixture == nullptr || fixture->universe() >= quint32(universes.count()))
            continue;
        QSharedPointer<GenericFader> fader = m_fadersMap.value(fixture->universe(), QSharedPointer<GenericFader>());
        if (fader.isNull())
            continue;
        FadeChannel *fc = fader->getChannelFader(m_doc, universes[fixture->universe()], fixtureId, channel);
        fader->remove(fc);
    }
    m_written = wanted;

    /* with nothing held, the faders themselves are let go */
    if (wanted.isEmpty())
    {
        for (QSharedPointer<GenericFader> &fader : m_fadersMap)
        {
            if (fader.isNull() == false)
                fader->requestDelete();
        }
        m_fadersMap.clear();
    }
}
