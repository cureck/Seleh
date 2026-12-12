/*
  Selah
  askconsole.cpp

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
#include <QFile>
#include <QDir>
#include <QSet>

#include "askconsole.h"
#include "stagemap.h"
#include "virtualconsole.h"
#include "vcsoloframe.h"
#include "vccuelist.h"
#include "vcbutton.h"
#include "vcslider.h"
#include "vcxypad.h"
#include "vcframe.h"
#include "vclabel.h"
#include "vcpage.h"
#include "inputoutputmap.h"
#include "fixturegroup.h"
#include "qlcchannel.h"
#include "rgbmatrix.h"
#include "universe.h"
#include "function.h"
#include "fixture.h"
#include "chaser.h"
#include "scene.h"
#include "doc.h"

#define KGuidesSuffix QStringLiteral(".guides.json")

AskConsole::AskConsole(Doc *doc, VirtualConsole *vc, StageMap *stageMap, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
    , m_vc(vc)
    , m_stageMap(stageMap)
{
    connect(m_vc, &VirtualConsole::locksChanged, this, &AskConsole::guidesChanged);
    if (m_stageMap != nullptr)
        connect(m_stageMap, &StageMap::mapChanged, this, &AskConsole::guidesChanged);
}

void AskConsole::setShowFile(const QString &fileName)
{
    m_showGuides.clear();

    /* guides written for this show: "<show name>.guides.json" next to it */
    if (fileName.isEmpty() == false)
    {
        QFileInfo show(fileName);
        QString baseName = show.completeBaseName();
        if (baseName.endsWith(".qxw"))
            baseName.chop(4);

        QFile file(show.absoluteDir().filePath(baseName + KGuidesSuffix));
        if (file.open(QIODevice::ReadOnly))
        {
            const QJsonArray guides = QJsonDocument::fromJson(file.readAll()).object().value("guides").toArray();
            for (const QJsonValue &value : guides)
            {
                const QJsonObject object = value.toObject();
                QStringList steps;
                const QJsonArray list = object.value("steps").toArray();
                for (const QJsonValue &step : list)
                    steps << step.toString();
                if (object.value("title").toString().isEmpty() || steps.isEmpty())
                    continue;
                QVariantMap guide;
                guide["title"] = object.value("title").toString();
                guide["steps"] = steps;
                m_showGuides << guide;
            }
        }
    }

    emit guidesChanged();
}

/*********************************************************************
 * Show me how
 *********************************************************************/

QVariantList AskConsole::guides() const
{
    /* the show's own guides first, then the ones that hold for any show with what it has */
    QVariantList list = m_showGuides;

    auto add = [&list](const QString &title, const QStringList &steps)
    {
        QVariantMap guide;
        guide["title"] = title;
        guide["steps"] = steps;
        list << guide;
    };

    /* the first cue list of the console, by its name */
    QString cueList;
    bool cards = false, holdToStop = false;
    const bool consoleReady = m_vc->loadStatus() != VirtualConsole::Loading;
    for (int p = 0; consoleReady && p < m_vc->pagesCount() && cueList.isEmpty(); p++)
    {
        if (m_vc->page(p) == nullptr)
            continue;
        const QList<VCWidget *> widgets = m_vc->page(p)->children(true);
        for (VCWidget *widget : widgets)
        {
            VCCueList *first = qobject_cast<VCCueList *>(widget);
            if (first == nullptr || first->chaser() == nullptr)
                continue;
            cueList = first->caption().simplified();
            cards = first->showCards();
            holdToStop = first->holdToStop();
            break;
        }
    }

    if (cueList.isEmpty() == false)
    {
        add(tr("Run the service"), QStringList()
            << tr("Find the cue list \"%1\".").arg(cueList)
            << tr("Touch GO. The first cue comes up.")
            << (cards ? tr("The card Now shows what is on stage. The card Next shows what GO brings.")
                      : tr("The cue that is on stage is marked in the list, and so is the next one."))
            << tr("Touch GO again for each next cue."));

        add(tr("Skip to another cue"), QStringList()
            << tr("In the cue list \"%1\", touch the cue you want. Nothing changes on stage yet.").arg(cueList)
            << (cards ? tr("The card Next now shows that cue.") : tr("That cue is now marked as the next one."))
            << tr("Touch GO. The stage goes to that cue.")
            << tr("From there, GO carries on down the list."));

        add(tr("Stop the cue list"), QStringList()
            << (holdToStop ? tr("Hold the stop key (the square) for a second. A short touch does nothing.")
                           : tr("Touch the stop key (the square)."))
            << tr("The cue goes out. What comes up with the show stays on.")
            << tr("GO starts the list again at the cue marked Next."));
    }

    add(tr("Give everything back to the cue"), QStringList()
        << tr("Look at the strip at the bottom. It lists every key, fader and light that was taken over.")
        << tr("Touch one entry to give that one back.")
        << tr("Touch Release all to give everything back at once.")
        << tr("Undo, next to it, steps back your last touch."));

    if (m_stageMap != nullptr && m_stageMap->available())
    {
        add(tr("Bring one light up, or change its colour"), QStringList()
            << tr("Touch Stage map at the top.")
            << tr("Touch the light on the map, or a group key above the map.")
            << tr("On the right, drag the Level bar or touch a level key. Touch a colour if the light has colours.")
            << tr("The light now ignores the cue. Give back, on the right, returns it to the cue."));

        add(tr("Aim a light somewhere else"), QStringList()
            << tr("Touch Stage map at the top.")
            << tr("Touch the light. Only lights that can move show Aim on the right.")
            << tr("Touch a place under Aim, or use the four arrow keys to move a little.")
            << tr("Give back sends the light home again."));
    }

    if (m_vc->lockedPagesCount() > 0)
    {
        add(tr("Open the other pages"), QStringList()
            << tr("Touch the lock key at the top right.")
            << tr("Type the PIN on the number pad. The tabs of the other pages come up.")
            << tr("Touch the lock key again when you are done. It also locks by itself after fifteen minutes."));
    }

    add(tr("Try things without the stage changing"), QStringList()
        << tr("Touch the ? key, then Practice.")
        << tr("The lights stay exactly as they are. Touch anything: keys, faders, GO.")
        << tr("Nothing reaches the stage and nothing is stored.")
        << tr("Touch End practice. The console goes back to where it was."));

    return list;
}

/*********************************************************************
 * What does this do?
 *********************************************************************/

QString AskConsole::pageOf(const VCWidget *widget) const
{
    for (const QObject *p = widget; p != nullptr; p = p->parent())
    {
        const VCPage *page = qobject_cast<const VCPage *>(p);
        if (page != nullptr)
            return page->caption();
    }
    return QString();
}

QString AskConsole::frameOf(const VCWidget *widget) const
{
    for (const QObject *p = widget->parent(); p != nullptr; p = p->parent())
    {
        if (qobject_cast<const VCPage *>(p) != nullptr)
            break;
        const VCFrame *frame = qobject_cast<const VCFrame *>(p);
        if (frame != nullptr && frame->caption().isEmpty() == false)
            return frame->caption();
    }
    return QString();
}

QString AskConsole::functionKind(const Function *function) const
{
    if (function == nullptr)
        return QString();
    switch (function->type())
    {
        case Function::SceneType: return tr("a look");
        case Function::ChaserType: return tr("a run of looks");
        case Function::SequenceType: return tr("a sequence");
        case Function::EFXType: return tr("a movement");
        case Function::RGBMatrixType: return tr("a colour effect");
        case Function::CollectionType: return tr("several looks at once");
        case Function::AudioType: return tr("a sound");
        case Function::VideoType: return tr("a video");
        case Function::ShowType: return tr("a timeline");
        case Function::ScriptType: return tr("a script");
        default: return tr("a function");
    }
}

QVariantMap AskConsole::describeWidget(quint32 id) const
{
    QVariantMap answer;
    QStringList lines;
    if (m_vc->loadStatus() == VirtualConsole::Loading)
        return answer;
    VCWidget *widget = m_vc->widget(id);
    if (widget == nullptr)
        return answer;

    QString caption = widget->caption().simplified();
    QString frame = frameOf(widget);

    if (VCButton *button = qobject_cast<VCButton *>(widget))
    {
        Function *function = m_doc->function(button->functionID());
        answer["title"] = tr("Key \"%1\"").arg(caption);

        switch (button->actionType())
        {
            case VCButton::Toggle:
                if (function != nullptr)
                {
                    lines << tr("A touch switches \"%1\" on (%2). Another touch switches it off.")
                                 .arg(function->name(), functionKind(function));
                    lines << (button->state() == VCButton::Active ? tr("It is on now.") : tr("It is off now."));
                }
                else
                {
                    lines << tr("Nothing is attached to this key yet.");
                }
            break;
            case VCButton::Flash:
                if (function != nullptr)
                    lines << tr("\"%1\" is on for as long as the key is held (%2).").arg(function->name(), functionKind(function));
                else
                    lines << tr("Nothing is attached to this key yet.");
            break;
            case VCButton::Blackout:
                lines << tr("Blackout: every light goes dark until the key is touched again. Nothing is lost; the cues keep running underneath.");
            break;
            case VCButton::StopAll:
                lines << tr("Stops everything that is running: cues, keys and effects.");
            break;
            case VCButton::Store:
                lines << tr("Store: touch this key, then a key to keep what is on stage in that key.");
            break;
            default:
            break;
        }

        /* one of several keys of which only one is on */
        for (QObject *p = button->parent(); p != nullptr; p = p->parent())
        {
            VCSoloFrame *solo = qobject_cast<VCSoloFrame *>(p);
            if (solo != nullptr)
            {
                lines << tr("Only one key of \"%1\" is on at a time: switching this one on switches the others off.")
                             .arg(solo->caption().simplified());
                break;
            }
        }
        if (button->actionType() == VCButton::Toggle || button->actionType() == VCButton::Flash)
            lines << tr("While it is on it is listed at the bottom, and Release all switches it off.");
    }
    else if (VCSlider *slider = qobject_cast<VCSlider *>(widget))
    {
        answer["title"] = tr("Fader \"%1\"").arg(caption);
        int percent = qRound(slider->value() * 100.0 / 255.0);

        switch (slider->sliderMode())
        {
            case VCSlider::Level:
            {
                QSet<quint32> fixtures;
                const QList<SceneValue> channels = slider->levelChannels();
                for (const SceneValue &scv : channels)
                    fixtures << scv.fxi;
                lines << (fixtures.count() == 1 ? tr("Sets the level of 1 light.")
                                                : tr("Sets the level of %1 lights.").arg(fixtures.count()));
                if (slider->monitorEnabled())
                {
                    lines << tr("It follows the cue until you move it. Moved, it holds the lights where you put them and ignores the cue.");
                    lines << tr("Its X, or Release all at the bottom, gives the lights back to the cue.");
                    lines << (slider->isOverriding() ? tr("It is holding the lights now, at %1%.").arg(percent)
                                                     : tr("It is following the cue now, at %1%.").arg(percent));
                }
                else
                {
                    lines << tr("It adds its level on top of the cue. It stands at %1%.").arg(percent);
                }
            }
            break;
            case VCSlider::Adjust:
            {
                Function *function = m_doc->function(slider->controlledFunction());
                if (function != nullptr)
                    lines << tr("Changes how strong \"%1\" is (%2). It stands at %3%.").arg(function->name(), functionKind(function)).arg(percent);
                else
                    lines << tr("Nothing is attached to this fader yet.");
            }
            break;
            case VCSlider::Submaster:
                lines << (frame.isEmpty() ? tr("Scales everything on this page. It stands at %1%.").arg(percent)
                                          : tr("Scales everything in \"%1\". It stands at %2%.").arg(frame).arg(percent));
                lines << tr("It only turns down: at 100% the cues show as they were made.");
            break;
            case VCSlider::GrandMaster:
                lines << tr("The grand master: dims every light of the rig together. It stands at %1%.").arg(percent);
                lines << tr("It only turns down: at 100% everything shows as it was made.");
            break;
            case VCSlider::GroupMaster:
            {
                QSet<quint32> fixtures;
                const QList<SceneValue> channels = slider->levelChannels();
                for (const SceneValue &scv : channels)
                    fixtures << scv.fxi;
                lines << tr("A master for %1 lights: it scales whatever the cue gives them. It stands at %2%.").arg(fixtures.count()).arg(percent);
                lines << tr("It only turns down: at 100% the cue shows as it was made.");
            }
            break;
            default:
            break;
        }
    }
    else if (VCCueList *cueList = qobject_cast<VCCueList *>(widget))
    {
        answer["title"] = tr("Cue list \"%1\"").arg(caption);
        int count = cueList->stepsCount();
        lines << (count == 1 ? tr("One cue.") : tr("%1 cues, run from the top.").arg(count));
        lines << tr("GO (the wide key) brings the cue marked Next.");
        lines << tr("To skip, touch any cue in the list and then GO.");
        lines << (cueList->holdToStop() ? tr("The square key stops the list: hold it for a second.")
                                        : tr("The square key stops the list."));
        lines << tr("The key with the bar and arrow goes back one cue.");
        if (cueList->recordEnabled())
            lines << tr("Update cue keeps what is on stage in the running cue. New cue adds it as a cue after the running one.");
    }
    else if (VCXYPad *pad = qobject_cast<VCXYPad *>(widget))
    {
        answer["title"] = tr("Pad \"%1\"").arg(caption);
        QSet<quint32> fixtures;
        const QList<SceneValue> channels = pad->positionChannels();
        for (const SceneValue &scv : channels)
            fixtures << scv.fxi;
        lines << (fixtures.count() == 1 ? tr("Aims 1 light: drag on the pad.") : tr("Aims %1 lights together: drag on the pad.").arg(fixtures.count()));
        lines << tr("While you hold them they ignore the cue. The red X on the pad, or Release all at the bottom, gives them back.");
    }
    else if (VCLabel *label = qobject_cast<VCLabel *>(widget))
    {
        if (label->keyText().isEmpty() == false)
        {
            answer["title"] = tr("Key \"%1\"").arg(label->keyText());
            lines << tr("Opens a note to read. It changes nothing on stage.");
        }
        else
        {
            answer["title"] = tr("A note");
            lines << tr("Text to read. It does nothing when touched.");
        }
    }
    else if (qobject_cast<VCPage *>(widget) != nullptr)
    {
        answer["title"] = tr("Page \"%1\"").arg(caption);
        lines << tr("There is no control at that spot. Touch a key, a fader or a list.");
    }
    else if (qobject_cast<VCSoloFrame *>(widget) != nullptr)
    {
        answer["title"] = tr("Group \"%1\"").arg(caption);
        lines << tr("The keys in this group exclude each other: only one is on at a time.");
    }
    else if (qobject_cast<VCFrame *>(widget) != nullptr)
    {
        answer["title"] = caption.isEmpty() ? tr("A group of controls") : tr("Group \"%1\"").arg(caption);
        lines << tr("A box that keeps controls together. Touch a key or fader inside it to ask about that one.");
    }
    else
    {
        answer["title"] = caption.isEmpty() ? tr("A display") : caption;
        lines << tr("This shows something. It does nothing when touched.");
    }

    answer["lines"] = lines;
    return answer;
}

/*********************************************************************
 * Why is that light on?
 *********************************************************************/

QStringList AskConsole::startersOf(quint32 sceneId) const
{
    QStringList starters;

    for (int p = 0; p < m_vc->pagesCount(); p++)
    {
        if (m_vc->page(p) == nullptr)
            continue;
        const QList<VCWidget *> widgets = m_vc->page(p)->children(true);
        for (VCWidget *widget : widgets)
        {
            if (VCButton *button = qobject_cast<VCButton *>(widget))
            {
                if (button->state() != VCButton::Active)
                    continue;
                Function *function = m_doc->function(button->functionID());
                if (function == nullptr)
                    continue;
                if (function->id() == sceneId || function->contains(sceneId))
                    starters << tr("the key \"%1\" on page \"%2\"").arg(button->caption().simplified(), pageOf(button));
            }
            else if (VCCueList *cueList = qobject_cast<VCCueList *>(widget))
            {
                Chaser *chaser = cueList->chaser();
                if (chaser == nullptr || chaser->isRunning() == false)
                    continue;
                int index = cueList->playbackIndex();
                ChaserStep *step = chaser->stepAt(index);
                if (step != nullptr && step->fid == sceneId)
                {
                    Function *function = m_doc->function(sceneId);
                    starters << tr("cue %1 \"%2\" of the cue list \"%3\"").arg(index + 1)
                                    .arg(function != nullptr ? function->name() : QString(), cueList->caption().simplified());
                }
            }
        }
    }

    Function *startup = m_doc->function(m_doc->startupFunction());
    if (startup != nullptr && startup->isRunning() && (startup->id() == sceneId || startup->contains(sceneId)))
        starters << tr("the look that comes up with the show (\"%1\")").arg(startup->name());

    return starters;
}

QVariantMap AskConsole::whyLight(QString markId) const
{
    QVariantMap answer;
    QStringList lines;
    if (m_stageMap == nullptr || m_vc->loadStatus() == VirtualConsole::Loading)
        return answer;

    const QList<quint32> fixtures = m_stageMap->fixturesOfMark(markId);
    if (fixtures.isEmpty())
        return answer;

    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    QStringList reasons;
    int brightest = 0;
    bool hasLevel = false;

    for (quint32 id : fixtures)
    {
        Fixture *fixture = m_doc->fixture(id);
        if (fixture == nullptr)
            continue;

        /* how bright it is on its way out: its dimmer if it has one, else its strongest colour */
        bool master = false;
        int level = 0;
        QSet<quint32> lightChannels;
        for (quint32 ch = 0; ch < fixture->channels(); ch++)
        {
            const QLCChannel *channel = fixture->channel(ch);
            if (channel == nullptr || channel->group() != QLCChannel::Intensity || channel->controlByte() != QLCChannel::MSB)
                continue;
            lightChannels << ch;
            if (channel->colour() == QLCChannel::NoColour)
                master = true;
        }
        for (quint32 ch : std::as_const(lightChannels))
        {
            const QLCChannel *channel = fixture->channel(ch);
            if (master && channel->colour() != QLCChannel::NoColour)
                continue;
            if (fixture->universe() < quint32(universes.count()))
                level = qMax(level, int(uchar(universes.at(fixture->universe())->preGMValue(fixture->address() + ch))));
            hasLevel = true;
        }
        brightest = qMax(brightest, level);

        /* 1. the stage map */
        QString held = m_stageMap->heldSummary(id);
        if (held.isEmpty() == false)
            reasons << tr("The stage map holds it (%1). Give back, on the map, returns it to the cue.").arg(held);

        /* 2. faders that hold its channels */
        for (int p = 0; p < m_vc->pagesCount(); p++)
        {
            if (m_vc->page(p) == nullptr)
                continue;
            const QList<VCWidget *> widgets = m_vc->page(p)->children(true);
            for (VCWidget *widget : widgets)
            {
                VCSlider *slider = qobject_cast<VCSlider *>(widget);
                if (slider == nullptr || slider->sliderMode() != VCSlider::Level)
                    continue;
                if (slider->monitorEnabled() && slider->isOverriding() == false)
                    continue;
                if (slider->monitorEnabled() == false && slider->value() == 0)
                    continue;
                bool mine = false;
                const QList<SceneValue> channels = slider->levelChannels();
                for (const SceneValue &scv : channels)
                {
                    if (scv.fxi == id && lightChannels.contains(scv.channel))
                        mine = true;
                }
                if (mine)
                    reasons << tr("The fader \"%1\" on page \"%2\" holds it at %3%.").arg(slider->caption().simplified(), pageOf(slider))
                                   .arg(qRound(slider->value() * 100.0 / 255.0));
            }
        }

        /* 3. looks that are running and give it light */
        const QList<Function *> functions = m_doc->functions();
        for (Function *function : functions)
        {
            if (function->isRunning() == false)
                continue;

            if (Scene *scene = qobject_cast<Scene *>(function))
            {
                int gives = 0;
                const QList<SceneValue> values = scene->values();
                for (const SceneValue &scv : values)
                {
                    if (scv.fxi == id && lightChannels.contains(scv.channel))
                    {
                        const QLCChannel *channel = fixture->channel(scv.channel);
                        if (master && channel->colour() != QLCChannel::NoColour)
                            continue;
                        gives = qMax(gives, int(scv.value));
                    }
                }
                if (gives == 0)
                    continue;

                QStringList starters = startersOf(scene->id());
                QString who = starters.isEmpty() ? tr("the look \"%1\"").arg(scene->name()) : starters.join(tr(", and "));
                who[0] = who.at(0).toUpper();
                reasons << tr("%1 gives it %2%.").arg(who).arg(qRound(gives * 100.0 / 255.0));
            }
            else if (RGBMatrix *matrix = qobject_cast<RGBMatrix *>(function))
            {
                FixtureGroup *group = m_doc->fixtureGroup(matrix->fixtureGroup());
                if (group != nullptr && group->fixtureList().contains(id))
                    reasons << tr("The colour effect \"%1\" is running on it.").arg(matrix->name());
            }
        }
    }

    reasons.removeDuplicates();

    QString label = m_stageMap->labelOfMark(markId);
    int percent = qRound(brightest * 100.0 / 255.0);
    if (hasLevel == false)
    {
        answer["title"] = label;
        lines << tr("This is not a light with a level of its own.");
    }
    else if (percent > 0)
    {
        answer["title"] = tr("%1 is on, at %2%").arg(label).arg(percent);
        if (reasons.isEmpty())
            lines << tr("Nothing on this console holds it: an effect, or something outside Selah, is lighting it.");
    }
    else
    {
        answer["title"] = tr("%1 is off").arg(label);
        if (reasons.isEmpty())
            lines << tr("No cue, key or fader gives it light right now.");
    }
    lines << reasons;

    /* what turns everything down */
    if (m_doc->inputOutputMap()->blackout())
        lines << tr("Blackout is on: every light is dark until it is switched off.");
    int grandMaster = qRound(m_doc->inputOutputMap()->grandMasterValue() * 100.0 / 255.0);
    if (grandMaster < 100)
        lines << tr("The grand master is at %1%, which dims everything.").arg(grandMaster);

    answer["lines"] = lines;
    return answer;
}
