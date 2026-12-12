/*
  Selah
  rigcheck.cpp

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
#include <QStandardPaths>
#include <QTextStream>
#include <QDateTime>
#include <QFileInfo>
#include <QDebug>
#include <QFile>
#include <QDir>

#include "rigcheck.h"
#include "selahstatus.h"
#include "app.h"
#include "doc.h"
#include "fixture.h"
#include "fixturegroup.h"
#include "function.h"
#include "universe.h"
#include "qlcchannel.h"
#include "outputpatch.h"
#include "fadechannel.h"
#include "mastertimer.h"
#include "genericfader.h"
#include "qlccapability.h"
#include "inputoutputmap.h"

#define KRigCheckSuffix   QStringLiteral(".rigcheck.json")
#define KArtNetPlugin     QStringLiteral("ArtNet")
#define KArtNetOutputUni  QStringLiteral("outputUni")

RigCheck::RigCheck(App *app, Doc *doc, SelahStatus *status, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_doc(doc)
    , m_status(status)
    , m_fromGroups(false)
    , m_running(false)
    , m_finished(false)
    , m_index(-1)
    , m_needsSave(false)
    , m_endedByAnswer(false)
    , m_valuesChanged(false)
    , m_keepFaders(false)
    , m_fadeTime(0)
    , m_sweepPhase(false)
    , m_runCount(0)
    , m_artNetOffset(0)
{
    connect(&m_sweepTimer, &QTimer::timeout, this, &RigCheck::flipSweep);
    m_doc->masterTimer()->registerDMXSource(this);
}

RigCheck::~RigCheck()
{
    m_doc->masterTimer()->unregisterDMXSource(this);
}

/*********************************************************************
 * State
 *********************************************************************/

bool RigCheck::available() const
{
    return m_steps.isEmpty() == false || m_doc->fixtureGroups().isEmpty() == false;
}

bool RigCheck::running() const
{
    return m_running;
}

bool RigCheck::finished() const
{
    return m_finished;
}

int RigCheck::stepNumber() const
{
    return m_answers.count() + 1;
}

int RigCheck::stepCount() const
{
    int count = 0;
    for (const QJsonValue &value : m_steps)
    {
        if (stepApplies(value.toObject()))
            count++;
    }
    return count;
}

QJsonObject RigCheck::currentStep() const
{
    if (m_index < 0 || m_index >= m_steps.count())
        return QJsonObject();
    return m_steps.at(m_index).toObject();
}

QString RigCheck::title() const
{
    return currentStep().value("title").toString();
}

QString RigCheck::question() const
{
    return currentStep().value("question").toString();
}

QString RigCheck::hint() const
{
    return currentStep().value("hint").toString();
}

QVariantList RigCheck::results() const
{
    return m_results;
}

QString RigCheck::reportPath() const
{
    return m_reportPath;
}

bool RigCheck::needsSave() const
{
    return m_needsSave;
}

/*********************************************************************
 * The questions
 *********************************************************************/

void RigCheck::setShowFile(const QString &fileName)
{
    if (m_running)
        stop();

    m_showFile = fileName;
    m_steps = QJsonArray();
    m_checkName.clear();
    m_finished = false;

    m_fromGroups = false;

    /* the questions written for this show: "<show name>.rigcheck.json" next to it */
    QString source;
    if (fileName.isEmpty() == false)
    {
        QFileInfo show(fileName);
        QString baseName = show.completeBaseName();
        if (baseName.endsWith(".qxw"))
            baseName.chop(4);

        QString beside = show.absoluteDir().filePath(baseName + KRigCheckSuffix);
        if (QFile::exists(beside))
        {
            source = beside;
        }
        else
        {
            /* a show that was renamed: one set of questions in the folder, and only one, is taken as its own */
            const QStringList others = show.absoluteDir().entryList(QStringList() << ("*" + KRigCheckSuffix), QDir::Files);
            if (others.count() == 1)
                source = show.absoluteDir().filePath(others.first());
        }
    }

    if (source.isEmpty() == false)
    {
        QFile file(source);
        if (file.open(QIODevice::ReadOnly))
        {
            QJsonParseError parseError;
            QJsonObject root = QJsonDocument::fromJson(file.readAll(), &parseError).object();
            if (parseError.error == QJsonParseError::NoError)
            {
                m_steps = root.value("steps").toArray();
                m_checkName = root.value("name").toString(QFileInfo(source).completeBaseName());
            }
            else
            {
                qWarning() << "[RigCheck]" << source << parseError.errorString();
            }
        }
    }

    /* no questions of its own: ask about the show's fixture groups, one by one */
    if (m_steps.isEmpty())
        buildGroupSteps();

    emit availableChanged();
    emit stateChanged();
}

void RigCheck::buildGroupSteps()
{
    m_steps = QJsonArray();
    m_fromGroups = true;
    m_checkName = tr("Fixture groups, one by one");

    const QList<FixtureGroup *> groups = m_doc->fixtureGroups();
    for (FixtureGroup *group : groups)
    {
        if (group->fixtureList().isEmpty())
            continue;

        QJsonObject light;
        light["group"] = group->name();
        light["intensity"] = 255;
        QJsonObject actions;
        actions["light"] = light;

        QJsonObject step;
        step["id"] = QString("group-%1").arg(group->id());
        step["title"] = group->name();
        step["question"] = tr("Are all the lights of this group on, and no others?");
        int count = group->fixtureList().count();
        step["hint"] = (count == 1 ? tr("Selah has lit the group \"%1\" (1 light) in white.")
                                   : tr("Selah has lit the group \"%1\" (%2 lights) in white."))
                           .arg(group->name(), QString::number(count));
        step["do"] = actions;
        step["yes"] = tr("The group answers as patched.");
        step["no"] = tr("Check the address, the mode and the universe of the lights in this group.");
        m_steps.append(step);
    }
}

bool RigCheck::stepApplies(const QJsonObject &step) const
{
    if (step.contains("if") == false)
        return true;

    QJsonObject condition = step.value("if").toObject();
    return m_answers.value(condition.value("step").toString()) == condition.value("answer").toString();
}

void RigCheck::start()
{
    if (available() == false)
        return;

    /* groups may have changed since the show was opened */
    if (m_fromGroups)
        buildGroupSteps();
    if (m_steps.isEmpty())
        return;

    m_answers.clear();
    m_results.clear();
    m_reportPath.clear();
    m_needsSave = false;
    m_endedByAnswer = false;
    m_finished = false;
    m_running = true;
    m_artNetOffset = 0;
    m_restore.clear();
    m_runCount++;
    showStep(0);
}

void RigCheck::showStep(int index)
{
    /* find the next question that applies and can be asked in this show */
    while (index < m_steps.count())
    {
        QJsonObject step = m_steps.at(index).toObject();
        if (stepApplies(step) == false)
        {
            index++;
            continue;
        }

        QJsonObject actions = step.value("do").toObject();
        bool canAsk = true;
        if (actions.contains("light") && lightValues(actions, false).isEmpty())
            canAsk = false;
        const QJsonArray functions = actions.value("functions").toArray();
        for (const QJsonValue &id : functions)
        {
            if (m_doc->function(quint32(id.toInt())) == nullptr)
                canAsk = false;
        }

        if (canAsk)
            break;

        QString id = step.value("id").toString();
        m_answers[id] = "missing";
        QVariantMap result;
        result["title"] = step.value("title").toString();
        result["answer"] = tr("Not asked");
        result["text"] = tr("The lights or the look this question needs are not in this show.");
        m_results << result;
        index++;
    }

    if (index >= m_steps.count())
    {
        finish();
        return;
    }

    m_index = index;
    applyActions(currentStep().value("do").toObject());
    emit stateChanged();
}

void RigCheck::answer(QString reply)
{
    if (m_running == false)
        return;

    QJsonObject step = currentStep();
    leaveStep(reply);

    QVariantMap result;
    result["title"] = step.value("title").toString();
    if (reply == "yes")
        result["answer"] = tr("Yes");
    else if (reply == "no")
        result["answer"] = tr("No");
    else
        result["answer"] = tr("Skipped");
    result["text"] = step.value(reply).toString();
    m_results << result;
    m_answers[step.value("id").toString()] = reply;

    /* an answer can make the remaining questions pointless */
    if (step.value("endOn").toString() == reply)
    {
        m_endedByAnswer = true;
        finish();
        return;
    }

    showStep(m_index + 1);
}

void RigCheck::stop()
{
    if (m_running == false)
        return;

    leaveStep("stopped");
    finish();
}

void RigCheck::close()
{
    m_finished = false;
    m_index = -1;
    emit stateChanged();
}

void RigCheck::leaveStep(const QString &reply)
{
    QJsonObject step = currentStep();

    for (quint32 id : std::as_const(m_startedFunctions))
    {
        Function *function = m_doc->function(id);
        if (function != nullptr)
            function->stop(FunctionParent::master());
    }
    m_startedFunctions.clear();

    clearOutput();

    QJsonObject after;
    if (reply == "yes")
        after = step.value("onYes").toObject();
    else
        after = step.value("onNo").toObject();   // "no", "skip" and "stopped" all undo a trial change

    if (after.contains("artnetOffset"))
        setArtNetOffset(after.value("artnetOffset").toInt());

    if (reply == "yes" && m_artNetOffset != 0)
    {
        /* a trial change that was confirmed stays, and has to be saved */
        m_doc->setModified();
        m_needsSave = true;
    }
}

void RigCheck::finish()
{
    clearOutput();

    /* pan and tilt have been put back where they stood: let go of them a moment
     * later, unless another check has started by then */
    int run = m_runCount;
    QTimer::singleShot(900, this, [this, run]()
    {
        if (run != m_runCount || m_running)
            return;
        QMutexLocker locker(&m_mutex);
        m_restore.clear();
        m_values.clear();
        m_keepFaders = false;
        m_valuesChanged = true;
    });

    m_running = false;
    m_finished = true;
    m_index = -1;
    m_reportPath = writeReport();
    emit stateChanged();
}

/*********************************************************************
 * What a question does on the rig
 *********************************************************************/

void RigCheck::applyActions(const QJsonObject &actions)
{
    if (actions.contains("artnetOffset"))
        setArtNetOffset(actions.value("artnetOffset").toInt());

    const QJsonArray functions = actions.value("functions").toArray();
    for (const QJsonValue &id : functions)
    {
        Function *function = m_doc->function(quint32(id.toInt()));
        if (function != nullptr && function->isRunning() == false)
        {
            function->start(m_doc->masterTimer(), FunctionParent::master());
            m_startedFunctions << function->id();
        }
    }

    /* remember where pan and tilt stand now: a question may move a light
     * a little from there, and nobody knows the room's angles from here */
    m_baseValues.clear();
    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    const QJsonArray specs = lightSpecs(actions);
    for (const QJsonValue &specValue : specs)
    {
        const QList<quint32> fixtures = fixturesOf(specValue.toObject());
        for (quint32 id : fixtures)
        {
            Fixture *fixture = m_doc->fixture(id);
            if (fixture == nullptr || fixture->universe() >= quint32(universes.count()))
                continue;
            for (quint32 ch = 0; ch < fixture->channels(); ch++)
            {
                const QLCChannel *channel = fixture->channel(ch);
                if (channel == nullptr || channel->controlByte() != QLCChannel::MSB)
                    continue;
                if (channel->group() != QLCChannel::Pan && channel->group() != QLCChannel::Tilt)
                    continue;
                quint64 key = (quint64(id) << 32) | ch;
                /* a channel an earlier question moved is held where it first stood */
                m_baseValues[key] = m_restore.contains(key)
                    ? m_restore.value(key)
                    : universes.at(fixture->universe())->preGMValue(fixture->address() + ch);
            }
        }
    }

    QList<SceneValue> valuesA = lightValues(actions, false);
    QList<SceneValue> valuesB = lightValues(actions, true);

    /* A channel that keeps its last value (pan, tilt, a shutter, a colour set to
     * "latest takes precedence") would stay where this question leaves it. Each one
     * goes on the put-back list with the value it has now. Levels that mix by
     * "highest takes precedence" fall back by themselves when the check lets go */
    for (const QList<SceneValue> &list : { valuesA, valuesB })
    {
        for (const SceneValue &scv : list)
        {
            quint64 key = (quint64(scv.fxi) << 32) | scv.channel;
            if (m_restore.contains(key))
                continue;
            Fixture *fixture = m_doc->fixture(scv.fxi);
            if (fixture == nullptr || fixture->universe() >= quint32(universes.count()))
                continue;
            Universe *universe = universes.at(fixture->universe());
            quint32 address = fixture->address() + scv.channel;
            if (universe->channelCapabilities(ushort(address)) & Universe::HTP)
                continue;
            m_restore[key] = m_baseValues.contains(key) ? m_baseValues.value(key)
                                                        : int(universe->preGMValue(int(address)));
        }
    }
    valuesA = withRestore(valuesA);
    valuesB = withRestore(valuesB);

    int period = 0;
    for (const QJsonValue &specValue : specs)
    {
        QJsonObject spec = specValue.toObject();
        if (spec.contains("alt"))
            period = qMax(period, spec.value("period").toInt(4000));
    }

    {
        QMutexLocker locker(&m_mutex);
        m_valuesA = valuesA;
        m_valuesB = valuesB;
        m_sweepPhase = false;
        m_values = valuesA;
        m_fadeTime = 400;
        m_keepFaders = false;
        m_valuesChanged = true;
    }

    if (period > 0)
        m_sweepTimer.start(period / 2);
    else
        m_sweepTimer.stop();
}

void RigCheck::flipSweep()
{
    QMutexLocker locker(&m_mutex);
    m_sweepPhase = !m_sweepPhase;
    m_values = m_sweepPhase ? m_valuesB : m_valuesA;
    m_fadeTime = uint(m_sweepTimer.interval() * 0.7);
    m_keepFaders = true;
    m_valuesChanged = true;
}

QList<SceneValue> RigCheck::withRestore(QList<SceneValue> values) const
{
    for (auto it = m_restore.constBegin(); it != m_restore.constEnd(); ++it)
    {
        quint32 fixture = quint32(it.key() >> 32);
        quint32 channel = quint32(it.key() & 0xFFFFFFFF);
        bool present = false;
        for (const SceneValue &scv : std::as_const(values))
        {
            if (scv.fxi == fixture && scv.channel == channel)
            {
                present = true;
                break;
            }
        }
        if (present == false)
            values.append(SceneValue(fixture, channel, uchar(qBound(0, it.value(), 255))));
    }
    return values;
}

void RigCheck::clearOutput()
{
    m_sweepTimer.stop();

    /* levels and colours are given back at once; pan and tilt are put back
     * where they stood and held there until the check ends */
    QList<SceneValue> hold = withRestore(QList<SceneValue>());

    QMutexLocker locker(&m_mutex);
    m_values = hold;
    m_valuesA.clear();
    m_valuesB.clear();
    m_fadeTime = 400;
    m_keepFaders = false;
    m_valuesChanged = true;
}

void RigCheck::setArtNetOffset(int offset)
{
    InputOutputMap *ioMap = m_doc->inputOutputMap();
    for (quint32 uni = 0; uni < ioMap->universesCount(); uni++)
    {
        for (int i = 0; i < ioMap->outputPatchesCount(uni); i++)
        {
            OutputPatch *patch = ioMap->outputPatch(uni, i);
            if (patch != nullptr && patch->isPatched() && patch->pluginName() == KArtNetPlugin)
                patch->setPluginParameter(KArtNetOutputUni, uni + quint32(offset));
        }
    }
    m_artNetOffset = offset;
}

QJsonArray RigCheck::lightSpecs(const QJsonObject &actions) const
{
    /* "light" is one description or a list of them */
    QJsonArray specs;
    if (actions.value("light").isArray())
        specs = actions.value("light").toArray();
    else if (actions.value("light").isObject())
        specs.append(actions.value("light"));
    return specs;
}

QList<quint32> RigCheck::fixturesOf(const QJsonObject &spec) const
{
    QList<quint32> list;

    const QJsonArray ids = spec.value("fixtures").toArray();
    for (const QJsonValue &id : ids)
    {
        if (m_doc->fixture(quint32(id.toInt())) != nullptr)
            list << quint32(id.toInt());
    }

    QString groupName = spec.value("group").toString();
    if (groupName.isEmpty() == false)
    {
        const QList<FixtureGroup *> groups = m_doc->fixtureGroups();
        for (FixtureGroup *group : groups)
        {
            if (group->name() != groupName)
                continue;
            const QList<quint32> fixtures = group->fixtureList();
            for (quint32 id : fixtures)
            {
                if (list.contains(id) == false && m_doc->fixture(id) != nullptr)
                    list << id;
            }
        }
    }

    return list;
}

QList<SceneValue> RigCheck::lightValues(const QJsonObject &actions, bool alternate) const
{
    QList<SceneValue> values;

    const QJsonArray specs = lightSpecs(actions);
    for (const QJsonValue &specValue : specs)
    {
        QJsonObject spec = specValue.toObject();

        /* the other end of a swing: the same description with a few values replaced */
        if (alternate && spec.contains("alt"))
        {
            const QJsonObject alt = spec.value("alt").toObject();
            for (auto it = alt.begin(); it != alt.end(); ++it)
                spec[it.key()] = it.value();
        }

        bool hasLevel = spec.contains("intensity") || spec.contains("colour");
        int intensity = spec.value("intensity").toInt(255);
        QJsonArray colour = spec.value("colour").toArray();
        int red = colour.count() == 3 ? colour.at(0).toInt() : 255;
        int green = colour.count() == 3 ? colour.at(1).toInt() : 255;
        int blue = colour.count() == 3 ? colour.at(2).toInt() : 255;
        int white = qMin(red, qMin(green, blue));

        const QList<quint32> fixtures = fixturesOf(spec);
        for (quint32 id : fixtures)
        {
            Fixture *fixture = m_doc->fixture(id);

            /* a fixture with no dimmer of its own is dimmed through its colours */
            bool hasMaster = false;
            for (quint32 ch = 0; ch < fixture->channels(); ch++)
            {
                const QLCChannel *channel = fixture->channel(ch);
                if (channel != nullptr && channel->group() == QLCChannel::Intensity &&
                    channel->colour() == QLCChannel::NoColour)
                    hasMaster = true;
            }
            qreal scale = hasMaster ? 1.0 : qreal(intensity) / 255.0;

            for (quint32 ch = 0; ch < fixture->channels(); ch++)
            {
                const QLCChannel *channel = fixture->channel(ch);
                if (channel == nullptr)
                    continue;

                bool set = false;
                int value = 0;
                int base = m_baseValues.value((quint64(id) << 32) | ch, 127);

                switch (channel->group())
                {
                    case QLCChannel::Intensity:
                        /* the fine half of a 16 bit level is left alone */
                        if (hasLevel == false || channel->controlByte() != QLCChannel::MSB)
                            break;
                        set = true;
                        switch (channel->colour())
                        {
                            case QLCChannel::NoColour: value = intensity; break;
                            case QLCChannel::Red: value = qRound(red * scale); break;
                            case QLCChannel::Green: value = qRound(green * scale); break;
                            case QLCChannel::Blue: value = qRound(blue * scale); break;
                            case QLCChannel::White: value = qRound(white * scale); break;
                            default: value = 0; break;
                        }
                    break;
                    case QLCChannel::Pan:
                    case QLCChannel::Tilt:
                    {
                        if (channel->controlByte() != QLCChannel::MSB)
                            break;
                        QString key = channel->group() == QLCChannel::Pan ? "pan" : "tilt";
                        if (spec.contains(key))
                        {
                            value = spec.value(key).toInt();
                            set = true;
                        }
                        else if (spec.contains(key + "By"))
                        {
                            value = base + spec.value(key + "By").toInt();
                            set = true;
                        }
                    }
                    break;
                    case QLCChannel::Shutter:
                        if (hasLevel && intensity > 0)
                        {
                            const QList<QLCCapability *> capabilities = channel->capabilities();
                            for (QLCCapability *capability : capabilities)
                            {
                                if (capability->preset() == QLCCapability::ShutterOpen)
                                {
                                    value = capability->middle();
                                    set = true;
                                    break;
                                }
                            }
                        }
                    break;
                    default:
                    break;
                }

                if (set)
                    values.append(SceneValue(id, ch, uchar(qBound(0, value, 255))));
            }
        }
    }

    return values;
}

void RigCheck::writeDMX(MasterTimer *timer, QList<Universe *> universes)
{
    Q_UNUSED(timer)

    QMutexLocker locker(&m_mutex);
    if (m_valuesChanged == false)
        return;
    m_valuesChanged = false;

    /* let go of what the previous question held (a swing keeps its faders) */
    if (m_keepFaders == false)
    {
        for (QSharedPointer<GenericFader> &fader : m_fadersMap)
        {
            if (fader.isNull() == false)
                fader->requestDelete();
        }
        m_fadersMap.clear();
    }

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

        /* on top of whatever cue or key is running, and given back when the question is answered */
        fc->addFlag(FadeChannel::Override);
        fc->setStart(fc->current());
        fc->setTarget(scv.value);
        fc->setFadeTime(m_fadeTime);
        fc->setReady(false);
        fc->setElapsed(0);
    }
}

/*********************************************************************
 * The report
 *********************************************************************/

QString RigCheck::writeReport() const
{
    QDateTime now = QDateTime::currentDateTime();
    QString text;
    QTextStream out(&text);

    out << "Selah rig check\n";
    out << "Check: " << m_checkName << "\n";
    out << "Show:  " << m_showFile << "\n";
    out << "Date:  " << now.toString("yyyy-MM-dd HH:mm") << "\n";
    out << "Build: " << m_app->appName() << " " << m_app->appVersion() << "\n";
    if (m_status != nullptr)
    {
        const QStringList lines = m_status->lines();
        for (const QString &line : lines)
            out << "       " << line << "\n";
    }
    out << "\n";

    int number = 1;
    for (const QVariant &var : m_results)
    {
        QVariantMap result = var.toMap();
        out << number++ << ". " << result.value("title").toString() << ": "
            << result.value("answer").toString().toUpper() << "\n";
        if (result.value("text").toString().isEmpty() == false)
            out << "   " << result.value("text").toString() << "\n";
    }

    if (m_results.isEmpty())
        out << "No question was answered.\n";
    if (m_endedByAnswer)
        out << "\nThe check ended here: the questions after this one depend on its answer.\n";
    else if (m_answers.count() < stepCount())
        out << "\nThe check was stopped before the last question.\n";
    if (m_needsSave)
        out << "\nA setting was changed during the check and kept. Save the show to keep it.\n";

    QString name = QString("%1 rig check %2.txt")
                       .arg(QFileInfo(m_showFile).completeBaseName(), now.toString("yyyy-MM-dd HHmmss"));

    QStringList folders;
    folders << QFileInfo(m_showFile).absolutePath()
            << QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
            << QDir::homePath();

    for (const QString &folder : std::as_const(folders))
    {
        QFile file(QDir(folder).filePath(name));
        if (file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            file.write(text.toUtf8());
            file.close();
            return file.fileName();
        }
    }

    qWarning() << "[RigCheck] the report could not be written";
    return QString();
}
