/*
  Selah
  safetynet.cpp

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

#include <QRegularExpression>
#include <QXmlStreamWriter>
#include <QSaveFile>
#include <QFileInfo>
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QDir>

#include "safetynet.h"
#include "showupdates.h"
#include "inputoutputmap.h"
#include "genericfader.h"
#include "fadechannel.h"
#include "mastertimer.h"
#include "outputpatch.h"
#include "qlcchannel.h"
#include "universe.h"
#include "fixture.h"
#include "virtualconsole.h"
#include "vccuelist.h"
#include "vcbutton.h"
#include "vcslider.h"
#include "vcxypad.h"
#include "vcframe.h"
#include "vcpage.h"
#include "function.h"
#include "chaser.h"
#include "scene.h"
#include "app.h"
#include "doc.h"

#define KCopiesFolder      QStringLiteral("Selah copies")
#define KSaveMarker        QStringLiteral(" before save")
#define KRecoveredMarker   QStringLiteral(" recovered")
#define KKeepSaveCopies    20
#define KTouchGroupMs      800
#define KUndoDepth         20
#define KSavedBannerMs     10000

SafetyNet *SafetyNet::s_instance = nullptr;

SafetyNet::SafetyNet(App *app, Doc *doc, VirtualConsole *vc, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_doc(doc)
    , m_vc(vc)
    , m_restoring(false)
{
    s_instance = this;

    /* the list of take-overs follows the console a few times a second */
    m_refreshTimer.setInterval(250);
    connect(&m_refreshTimer, &QTimer::timeout, this, &SafetyNet::refresh);
    m_refreshTimer.start();

    m_savedTimer.setSingleShot(true);
    m_savedTimer.setInterval(KSavedBannerMs);
    connect(&m_savedTimer, &QTimer::timeout, this, &SafetyNet::dismissSaved);

    /* Practice ends by itself when nobody has touched the console for ten minutes
     * (a test run sets a shorter time) */
    bool ok = false;
    int idle = qEnvironmentVariableIntValue("SELAH_PRACTICE_IDLE_MS", &ok);
    m_practiceIdle.setSingleShot(true);
    m_practiceIdle.setInterval(ok && idle > 0 ? idle : 10 * 60 * 1000);
    connect(&m_practiceIdle, &QTimer::timeout, this, [this]()
    {
        if (m_practice && m_practiceEnding == false)
        {
            endPractice();
            emit notice(tr("Practice ended by itself: nobody touched the console for a while"));
        }
    });
    connect(this, &SafetyNet::touched, this, [this]()
    {
        if (m_practice && m_practiceEnding == false)
            m_practiceIdle.start();
    });
    m_practiceRelease.setInterval(100);
    connect(&m_practiceRelease, &QTimer::timeout, this, &SafetyNet::checkPracticeRelease);

    m_doc->masterTimer()->registerDMXSource(this);
}

SafetyNet::~SafetyNet()
{
    m_doc->masterTimer()->unregisterDMXSource(this);
    if (s_instance == this)
        s_instance = nullptr;
}

SafetyNet *SafetyNet::instance()
{
    return s_instance;
}

QVariantList SafetyNet::takeOvers() const
{
    return m_takeOvers;
}

int SafetyNet::takeOverCount() const
{
    return m_takeOvers.count();
}

bool SafetyNet::canUndo() const
{
    return m_undo.isEmpty() == false;
}

QString SafetyNet::undoLabel() const
{
    return m_undo.isEmpty() ? QString() : m_undo.last().label;
}

QString SafetyNet::savedLabel() const
{
    return m_savedLabel;
}

QString SafetyNet::savedNote() const
{
    return m_savedNote;
}

QString SafetyNet::recoveredTime() const
{
    return m_recoveredTime;
}

/*********************************************************************
 * The console
 *********************************************************************/

QList<VCWidget *> SafetyNet::allWidgets() const
{
    QList<VCWidget *> list;
    if (m_vc->loadStatus() == VirtualConsole::Loading)
        return list;

    for (int i = 0; i < m_vc->pagesCount(); i++)
    {
        VCPage *page = m_vc->page(i);
        if (page != nullptr)
            list.append(page->children(true));
    }
    return list;
}

/** Switch a latching key over: lit to dark, dark to lit. (For such a key every call
 *  of requestStateChange flips it; a blackout key takes the state it is to have) */
static void toggleKey(VCButton *button)
{
    button->requestStateChange(button->state() != VCButton::Active);
}

static QString plainText(QString text)
{
    static const QRegularExpression tags("<[^>]*>");
    text.replace("<br>", " ", Qt::CaseInsensitive);
    text.remove(tags);
    return text.simplified();
}

QString SafetyNet::labelFor(VCWidget *widget) const
{
    static const QRegularExpression trailingNote("\\s*\\([^)]*\\)\\s*$");

    QString name = plainText(widget->caption());

    /* "Blue" or "Aim" says little without the frame it sits in. The outermost frame
     * below the page names the area ("Altar wash aim"); a note in brackets at the end
     * of its caption ("(X gives it back)") is left off */
    QString frameName;
    for (QObject *p = widget->parent(); p != nullptr; p = p->parent())
    {
        VCFrame *frame = qobject_cast<VCFrame *>(p);
        if (frame == nullptr || qobject_cast<VCPage *>(p) != nullptr)
            continue;
        QString caption = plainText(frame->caption());
        caption.remove(trailingNote);
        if (caption.isEmpty() == false)
            frameName = caption;
    }

    if (name.isEmpty())
        return frameName;
    if (frameName.isEmpty() || frameName.compare(name, Qt::CaseInsensitive) == 0)
        return name;
    return QString("%1: %2").arg(frameName, name);
}

ConsoleState SafetyNet::captureState() const
{
    ConsoleState state;
    state.storeArmed = VCStoreMode::instance()->armed();

    const QList<VCWidget *> widgets = allWidgets();
    for (VCWidget *widget : widgets)
    {
        switch (widget->type())
        {
            case VCWidget::ButtonWidget:
            {
                VCButton *button = qobject_cast<VCButton *>(widget);
                if (button != nullptr &&
                    (button->actionType() == VCButton::Toggle || button->actionType() == VCButton::Blackout))
                    state.buttons[button->id()] = button->state() == VCButton::Active;
            }
            break;
            case VCWidget::SliderWidget:
            {
                VCSlider *slider = qobject_cast<VCSlider *>(widget);
                if (slider != nullptr)
                {
                    ConsoleState::Slider entry;
                    entry.value = slider->value();
                    entry.overriding = slider->isOverriding();
                    state.sliders[slider->id()] = entry;
                }
            }
            break;
            case VCWidget::XYPadWidget:
            {
                VCXYPad *pad = qobject_cast<VCXYPad *>(widget);
                if (pad != nullptr)
                {
                    ConsoleState::Pad entry;
                    entry.holding = pad->isHolding();
                    entry.position = pad->currentPosition();
                    entry.preset = pad->activePresetId();
                    state.pads[pad->id()] = entry;
                }
            }
            break;
            case VCWidget::CueListWidget:
            {
                VCCueList *cueList = qobject_cast<VCCueList *>(widget);
                if (cueList != nullptr)
                {
                    ConsoleState::CueList entry;
                    entry.running = cueList->playbackStatus() != VCCueList::Stopped;
                    entry.index = cueList->playbackIndex();
                    entry.armed = cueList->armedIndex();
                    state.cueLists[cueList->id()] = entry;
                }
            }
            break;
            default:
            break;
        }
    }

    return state;
}

void SafetyNet::restoreState(const ConsoleState &state)
{
    m_restoring = true;

    const QList<VCWidget *> widgets = allWidgets();

    /* the cue first: it is what everything else sits on */
    for (VCWidget *widget : widgets)
    {
        VCCueList *cueList = qobject_cast<VCCueList *>(widget);
        if (cueList == nullptr || state.cueLists.contains(cueList->id()) == false)
            continue;
        const ConsoleState::CueList want = state.cueLists.value(cueList->id());
        cueList->restorePlayback(want.running, want.index, want.armed);
    }

    /* keys: first the ones to switch off, then the ones to switch on
     * (in a frame where one key lets go of the others, the order matters) */
    for (int pass = 0; pass < 2; pass++)
    {
        for (VCWidget *widget : widgets)
        {
            VCButton *button = qobject_cast<VCButton *>(widget);
            if (button == nullptr || state.buttons.contains(button->id()) == false)
                continue;

            bool want = state.buttons.value(button->id());
            bool lit = button->state() == VCButton::Active;
            if ((pass == 0 && want == false && lit) ||
                (pass == 1 && want && button->state() == VCButton::Inactive))
            {
                toggleKey(button);
            }
        }
    }

    for (VCWidget *widget : widgets)
    {
        VCSlider *slider = qobject_cast<VCSlider *>(widget);
        if (slider != nullptr && state.sliders.contains(slider->id()))
        {
            const ConsoleState::Slider want = state.sliders.value(slider->id());
            if (slider->sliderMode() == VCSlider::Level && slider->monitorEnabled())
            {
                if (want.overriding)
                    slider->takeOver(want.value);
                else if (slider->isOverriding())
                    slider->setIsOverriding(false);
            }
            else if (slider->value() != want.value)
            {
                slider->setValue(want.value);
            }
            continue;
        }

        VCXYPad *pad = qobject_cast<VCXYPad *>(widget);
        if (pad != nullptr && state.pads.contains(pad->id()))
        {
            const ConsoleState::Pad want = state.pads.value(pad->id());
            if (want.holding == false)
            {
                if (pad->isHolding())
                    pad->releasePosition();
            }
            else
            {
                if (want.preset >= 0 && want.preset != pad->activePresetId())
                    pad->applyPreset(quint8(want.preset));
                if (pad->currentPosition() != want.position || pad->isHolding() == false)
                {
                    pad->setCurrentPosition(want.position);
                    pad->grab();
                }
            }
        }
    }

    VCStoreMode::instance()->setArmed(state.storeArmed);

    m_restoring = false;
    refresh();
}

/*********************************************************************
 * Take-overs
 *********************************************************************/

void SafetyNet::refresh()
{
    QVariantList list;

    const QList<VCWidget *> widgets = allWidgets();
    for (VCWidget *widget : widgets)
    {
        QVariantMap entry;

        if (VCSlider *slider = qobject_cast<VCSlider *>(widget))
        {
            int percent = qRound(slider->value() * 100.0 / 255.0);
            switch (slider->sliderMode())
            {
                case VCSlider::Level:
                    /* a fader that follows the stage until it is moved. A plain level fader has
                     * nothing underneath to give it back to, so it is not a take-over */
                    if (slider->monitorEnabled() && slider->isOverriding())
                    {
                        entry["kind"] = "fader";
                        entry["label"] = QString("%1 %2%").arg(labelFor(slider)).arg(percent);
                    }
                break;
                case VCSlider::GrandMaster:
                case VCSlider::Submaster:
                    /* A master is not a take-over, but one that was turned down since the
                     * show was opened explains a dim room. A level it was saved with is
                     * how the show is meant to be, and gets no line */
                    if (m_masterBaseline.contains(slider->id()) == false)
                        m_masterBaseline[slider->id()] = slider->value();
                    if (slider->value() < m_masterBaseline.value(slider->id()))
                    {
                        entry["kind"] = "master";
                        entry["held"] = true;
                        entry["label"] = QString("%1 %2%").arg(labelFor(slider)).arg(percent);
                    }
                break;
                default:
                break;
            }
        }
        else if (VCXYPad *pad = qobject_cast<VCXYPad *>(widget))
        {
            if (pad->isHolding())
            {
                QString label = labelFor(pad);
                entry["kind"] = "pad";
                entry["label"] = label.contains(tr("aim"), Qt::CaseInsensitive) ? label : tr("%1 (aim)").arg(label);
            }
        }
        else if (VCButton *button = qobject_cast<VCButton *>(widget))
        {
            if (button->actionType() == VCButton::Toggle && button->state() == VCButton::Active &&
                button->functionID() != m_doc->startupFunction())
            {
                entry["kind"] = "key";
                entry["label"] = labelFor(button);
            }
        }

        if (entry.isEmpty() == false)
        {
            entry["id"] = widget->id();
            if (entry.contains("held") == false)
                entry["held"] = false;
            list << entry;
        }
    }

    /* what can be given back comes first; masters that are only shown come last */
    QVariantList ordered;
    for (const QVariant &var : std::as_const(list))
    {
        if (var.toMap().value("held").toBool() == false)
            ordered << var;
    }
    /* what was taken over outside the console widgets (the stage map) */
    for (const QVariant &var : std::as_const(m_external))
    {
        QVariantMap entry = var.toMap();
        entry["kind"] = "map";
        entry["held"] = false;
        entry["external"] = true;
        ordered << entry;
    }
    for (const QVariant &var : std::as_const(list))
    {
        if (var.toMap().value("held").toBool())
            ordered << var;
    }

    if (ordered != m_takeOvers)
    {
        m_takeOvers = ordered;
        emit takeOversChanged();
    }
}

void SafetyNet::setExternalTakeOvers(const QVariantList &items)
{
    if (items == m_external)
        return;
    m_external = items;
    refresh();
}

void SafetyNet::releaseExternal(QString id)
{
    emit touched();
    emit externalRelease(id);
}

void SafetyNet::showOpened()
{
    /* a show that is opened while Practice is on ends it: its outputs are new ones */
    if (m_practice)
    {
        m_practiceRelease.stop();
        m_practiceIdle.stop();
        holdOutputs(false);
        m_practice = false;
        m_practiceEnding = false;
        emit practiceChanged();
    }

    m_masterBaseline.clear();
    m_undo.clear();
    m_sinceTouch.invalidate();
    m_store = StoreInfo();
    emit undoChanged();
    dismissSaved();
    refresh();
}

void SafetyNet::release(quint32 widgetId)
{
    VCWidget *widget = m_vc->widget(widgetId);
    if (widget == nullptr)
        return;

    noteTouch(widget, tr("Release %1").arg(labelFor(widget)));
    m_restoring = true;

    if (VCSlider *slider = qobject_cast<VCSlider *>(widget))
    {
        if (slider->sliderMode() == VCSlider::Level && slider->monitorEnabled())
            slider->setIsOverriding(false);
    }
    else if (VCXYPad *pad = qobject_cast<VCXYPad *>(widget))
    {
        pad->releasePosition();
    }
    else if (VCButton *button = qobject_cast<VCButton *>(widget))
    {
        if (button->actionType() == VCButton::Toggle && button->state() == VCButton::Active)
        {
            toggleKey(button);
        }
    }

    m_restoring = false;
    refresh();
}

void SafetyNet::releaseAll()
{
    /* one step for Undo, whatever the number of things given back */
    m_sinceTouch.invalidate();
    noteTouch(nullptr, tr("Release all"));
    m_restoring = true;

    /* Pads and faders first, keys a moment later: a pad lets go on the next tick of
     * the engine, and while a key still runs, what the pad or a fader gives back goes
     * to that key's look, so the stage settles where the key had it */
    QList<quint32> keys;
    const QVariantList list = m_takeOvers;
    for (const QVariant &var : list)
    {
        QVariantMap entry = var.toMap();
        if (entry.value("held").toBool())
            continue;

        VCWidget *widget = m_vc->widget(entry.value("id").toUInt());
        if (VCSlider *slider = qobject_cast<VCSlider *>(widget))
        {
            if (slider->monitorEnabled())
                slider->setIsOverriding(false);
        }
        else if (VCXYPad *pad = qobject_cast<VCXYPad *>(widget))
        {
            pad->releasePosition();
        }
        else if (qobject_cast<VCButton *>(widget) != nullptr)
        {
            keys << widget->id();
        }
    }

    m_restoring = false;
    m_sinceTouch.invalidate();

    /* and what the stage map holds */
    if (m_external.isEmpty() == false)
        emit externalRelease(QString());

    refresh();

    if (keys.isEmpty())
        return;

    QTimer::singleShot(150, this, [this, keys]()
    {
        m_restoring = true;
        for (quint32 id : keys)
        {
            VCButton *button = qobject_cast<VCButton *>(m_vc->widget(id));
            if (button != nullptr && button->actionType() == VCButton::Toggle && button->state() == VCButton::Active)
                toggleKey(button);
        }
        m_restoring = false;
        m_sinceTouch.invalidate();
        refresh();
    });
}

/*********************************************************************
 * Undo
 *********************************************************************/

void SafetyNet::noteTouch(VCWidget *widget, const QString &what)
{
    if (m_restoring || m_vc->loadStatus() == VirtualConsole::Loading)
        return;

    emit touched();

    /* touches that follow each other closely are one step (a fader on its way, a double tap) */
    if (m_sinceTouch.isValid() && m_sinceTouch.elapsed() < KTouchGroupMs)
    {
        m_sinceTouch.restart();
        return;
    }
    m_sinceTouch.restart();

    UndoPoint point;
    point.state = captureState();
    point.label = what.isEmpty() ? (widget != nullptr ? labelFor(widget) : QString()) : what;
    m_undo.append(point);
    while (m_undo.count() > KUndoDepth)
        m_undo.removeFirst();

    emit undoChanged();
}

void SafetyNet::undo()
{
    if (m_undo.isEmpty())
        return;

    UndoPoint point = m_undo.takeLast();
    restoreState(point.state);
    m_sinceTouch.invalidate();
    emit undoChanged();
}

/*********************************************************************
 * Looks saved the moment they are stored
 *********************************************************************/

bool SafetyNet::savesAtOnce(VCWidget *widget) const
{
    if (m_practice)
        return false;

    QString showFile = m_app->fileName();
    if (showFile.isEmpty() || showFile.endsWith(".gz") || QFile::exists(showFile) == false)
        return false;

    /* the keeper of the console (normal start) */
    if (m_app->accessMask() & App::AC_VCEditing)
        return true;

    /* or someone who opened a page that is locked with a PIN */
    for (QObject *p = widget; p != nullptr; p = p->parent())
    {
        VCPage *page = qobject_cast<VCPage *>(p);
        if (page != nullptr)
            return page->PIN() != 0;
    }
    return false;
}

bool SafetyNet::savesAtOnceById(quint32 widgetId) const
{
    VCWidget *widget = m_vc->widget(widgetId);
    return widget != nullptr && savesAtOnce(widget);
}

void SafetyNet::beginStore(VCWidget *widget, const QList<Scene *> &scenes, quint32 chaserId)
{
    m_store = StoreInfo();
    m_store.active = true;
    m_store.console = captureState();
    m_store.wasModified = m_doc->isModified();
    m_store.atOnce = savesAtOnce(widget);
    m_store.chaserId = chaserId;

    for (Scene *scene : scenes)
    {
        if (scene != nullptr)
            m_store.sceneValues[scene->id()] = scene->values();
    }

    Chaser *chaser = qobject_cast<Chaser *>(m_doc->function(chaserId));
    if (chaser != nullptr)
        m_store.chaserSteps = chaser->stepsCount();

    /* the page the store was made from: what is given back afterwards is on it */
    for (QObject *p = widget; p != nullptr; p = p->parent())
    {
        VCPage *page = qobject_cast<VCPage *>(p);
        if (page != nullptr)
            m_store.pageWidget = page->id();
    }
}

QString SafetyNet::copiesFolder() const
{
    return QFileInfo(m_app->fileName()).absoluteDir().filePath(KCopiesFolder);
}

void SafetyNet::pruneCopies(const QString &marker, int keep) const
{
    QDir dir(copiesFolder());
    const QStringList copies = dir.entryList(QStringList() << QString("*%1.qxw").arg(marker), QDir::Files, QDir::Name);
    for (int i = 0; i < copies.count() - keep; i++)
        dir.remove(copies.at(i));
}

bool SafetyNet::writeFunctionsToFile(const QList<quint32> &changed, const QList<quint32> &added,
                                     QByteArray &before, QString &error)
{
    const QString showFile = m_app->fileName();

    QFile file(showFile);
    if (file.open(QIODevice::ReadOnly) == false)
    {
        error = tr("the show file cannot be read");
        return false;
    }
    before = file.readAll();
    file.close();

    QString dtdName;
    XmlNodePtr root = ShowUpdates::readXml(before, error, &dtdName);
    if (root.isNull())
        return false;

    QString pathError;
    const QList<XmlNode *> engines = ShowUpdates::select(root, "Engine", pathError);
    if (engines.count() != 1)
    {
        error = tr("the show file has no engine part");
        return false;
    }
    XmlNode *engine = engines.first();

    QList<quint32> all = changed;
    all.append(added);
    for (quint32 id : std::as_const(all))
    {
        Function *function = m_doc->function(id);
        if (function == nullptr)
            continue;

        /* the function as the app itself writes it */
        QByteArray xml;
        QXmlStreamWriter writer(&xml);
        writer.writeStartElement("fragment");
        function->saveXML(&writer);
        writer.writeEndElement();

        QString fragmentError;
        XmlNodePtr fragment = ShowUpdates::readXml(xml, fragmentError);
        if (fragment.isNull() || fragment->children.count() != 1)
        {
            error = tr("the look \"%1\" could not be written (%2)").arg(function->name(), fragmentError);
            return false;
        }
        XmlNodePtr node = fragment->children.first();
        node->parent = engine;

        int position = -1, lastFunction = -1;
        for (int i = 0; i < engine->children.count(); i++)
        {
            const XmlNodePtr &child = engine->children.at(i);
            if (child->name != "Function")
                continue;
            lastFunction = i;
            if (child->attribute("ID") == QString::number(id))
                position = i;
        }

        if (position >= 0)
        {
            engine->children[position] = node;
        }
        else if (added.contains(id))
        {
            engine->children.insert(lastFunction + 1, node);
        }
        else
        {
            /* a look made since the show was last saved in full: the file does not know it yet */
            error = tr("the look \"%1\" is not in the show file yet").arg(function->name());
            return false;
        }
    }

    const QByteArray after = ShowUpdates::writeXml(root, dtdName);
    if (ShowUpdates::readXml(after, error).isNull())
        return false;

    /* a copy of the show as it was, then the new one in one step */
    QDir().mkpath(copiesFolder());
    QString baseName = QFileInfo(showFile).completeBaseName();
    QString copyName = QString("%1 %2%3.qxw").arg(baseName, QDateTime::currentDateTime().toString("yyyy-MM-dd HHmmss"), KSaveMarker);
    QString copyPath = QDir(copiesFolder()).filePath(copyName);
    QFile::remove(copyPath);
    if (QFile::copy(showFile, copyPath) == false)
    {
        error = tr("a copy of the show could not be made in \"%1\"").arg(copiesFolder());
        return false;
    }

    QSaveFile out(showFile);
    if (out.open(QIODevice::WriteOnly) == false || out.write(after) != after.size() || out.commit() == false)
    {
        error = tr("the show file could not be written");
        return false;
    }

    pruneCopies(KSaveMarker, KKeepSaveCopies);
    return true;
}

void SafetyNet::endStore(const QString &label, const QList<quint32> &changed, const QList<quint32> &added,
                         quint32 keepRunning)
{
    if (m_store.active == false)
        return;
    m_store.active = false;

    if (m_store.atOnce == false)
        return;

    QByteArray before;
    QString error;
    if (writeFunctionsToFile(changed, added, before, error) == false)
    {
        /* the look is stored in the console as before; it is only not in the file yet */
        emit notice(tr("Stored, but not saved to the show file: %1. Save the show from the Actions menu.").arg(error));
        return;
    }

    /* nothing else was waiting to be saved: the show is as saved again */
    if (m_store.wasModified == false)
        m_doc->resetModified();

    m_saved = SavedInfo();
    m_saved.valid = true;
    m_saved.fileBefore = before;
    m_saved.showFile = m_app->fileName();
    m_saved.store = m_store;
    m_saved.added = added;

    /* What was just stored is given back: the stage now shows what the look holds.
     * A key that was just filled is switched on first, so the stage does not move */
    m_restoring = true;
    if (keepRunning != UINT_MAX)
    {
        Function *function = m_doc->function(keepRunning);
        if (function != nullptr && function->isRunning() == false)
        {
            const QList<VCWidget *> widgets = allWidgets();
            for (VCWidget *widget : widgets)
            {
                VCButton *button = qobject_cast<VCButton *>(widget);
                if (button != nullptr && button->actionType() == VCButton::Toggle &&
                    button->functionID() == keepRunning && button->state() == VCButton::Inactive)
                {
                    toggleKey(button);
                    break;
                }
            }
        }
    }

    /* Everything the stored look now holds: a take-over is given back when the look
     * holds every channel it drives. One that also drives other channels stays in the
     * tray, because giving it back would change the stage */
    QSet<quint64> stored;
    QList<quint32> storedIds = changed;
    storedIds.append(added);
    for (quint32 id : std::as_const(storedIds))
    {
        Scene *scene = qobject_cast<Scene *>(m_doc->function(id));
        if (scene == nullptr)
            continue;
        const QList<SceneValue> values = scene->values();
        for (const SceneValue &scv : values)
            stored.insert((quint64(scv.fxi) << 32) | scv.channel);
    }
    auto covered = [&stored](const QList<SceneValue> &channels)
    {
        if (channels.isEmpty())
            return false;
        for (const SceneValue &scv : channels)
        {
            if (stored.contains((quint64(scv.fxi) << 32) | scv.channel) == false)
                return false;
        }
        return true;
    };

    const QList<VCWidget *> widgets = allWidgets();
    for (VCWidget *widget : widgets)
    {
        if (VCSlider *slider = qobject_cast<VCSlider *>(widget))
        {
            if (slider->sliderMode() == VCSlider::Level && slider->monitorEnabled() && slider->isOverriding() &&
                covered(slider->levelChannels()))
                slider->setIsOverriding(false);
        }
        else if (VCXYPad *pad = qobject_cast<VCXYPad *>(widget))
        {
            if (pad->isHolding() && covered(pad->positionChannels()))
                pad->releasePosition();
        }
        else if (VCButton *button = qobject_cast<VCButton *>(widget))
        {
            /* a latched key whose look is now part of what was stored; a key that was just filled stays on */
            if (button->actionType() != VCButton::Toggle || button->state() != VCButton::Active ||
                button->functionID() == keepRunning || button->functionID() == m_doc->startupFunction() ||
                button->functionID() == m_store.chaserId)
                continue;
            Scene *scene = qobject_cast<Scene *>(m_doc->function(button->functionID()));
            if (scene != nullptr && covered(scene->values()))
                toggleKey(button);
        }
    }
    m_restoring = false;
    m_sinceTouch.invalidate();
    refresh();

    /* the touches that led to this look are spent: the Undo for them now is the Undo of the save */
    m_undo.clear();
    emit undoChanged();

    m_savedLabel = label;
    m_savedNote = tr("Saved to the show file. A copy from before is in \"%1\".").arg(KCopiesFolder);
    m_savedTimer.start();
    emit savedChanged();
}

void SafetyNet::dismissSaved()
{
    m_savedTimer.stop();
    m_saved = SavedInfo();
    if (m_savedLabel.isEmpty() == false)
    {
        m_savedLabel.clear();
        m_savedNote.clear();
        emit savedChanged();
    }
}

void SafetyNet::undoSave()
{
    if (m_saved.valid == false)
        return;

    SavedInfo saved = m_saved;
    m_saved = SavedInfo();
    m_savedTimer.stop();

    /* the show file, byte for byte what it was */
    if (saved.showFile == m_app->fileName())
    {
        QSaveFile out(saved.showFile);
        if (out.open(QIODevice::WriteOnly) == false || out.write(saved.fileBefore) != saved.fileBefore.size() ||
            out.commit() == false)
            emit notice(tr("The show file could not be put back. The copy from before is in \"%1\".").arg(KCopiesFolder));
    }

    /* the looks in the console */
    for (auto it = saved.store.sceneValues.constBegin(); it != saved.store.sceneValues.constEnd(); ++it)
    {
        Scene *scene = qobject_cast<Scene *>(m_doc->function(it.key()));
        if (scene == nullptr)
            continue;

        const QList<SceneValue> now = scene->values();
        for (const SceneValue &scv : now)
        {
            if (it.value().contains(scv) == false)
                scene->unsetValue(scv.fxi, scv.channel);
        }
        /* no HTP check: a running look has to take the old value even where it is lower */
        for (const SceneValue &scv : it.value())
            scene->setValue(scv, false, false);
    }

    /* a cue that was added goes again */
    Chaser *chaser = qobject_cast<Chaser *>(m_doc->function(saved.store.chaserId));
    for (quint32 id : std::as_const(saved.added))
    {
        if (chaser != nullptr)
        {
            for (int i = chaser->stepsCount() - 1; i >= 0; i--)
            {
                ChaserStep *step = chaser->stepAt(i);
                if (step != nullptr && step->fid == id)
                    chaser->removeStep(i);
            }
        }
        Function *function = m_doc->function(id);
        if (function != nullptr)
        {
            if (function->isRunning())
                function->stop(FunctionParent::master());
            m_doc->deleteFunction(id);
        }
    }
    if (chaser != nullptr && saved.added.isEmpty() == false)
        emit cuesChanged(chaser->id());

    /* the keys, faders and pads as they stood before the store */
    restoreState(saved.store.console);
    m_undo.clear();
    emit undoChanged();

    if (saved.store.wasModified == false)
        m_doc->resetModified();

    m_savedLabel.clear();
    m_savedNote.clear();
    emit savedChanged();
}

/*********************************************************************
 * A session that did not end properly
 *********************************************************************/

void SafetyNet::checkForRecovery(const QString &showFile)
{
    QString autosave = showFile;
    autosave.remove(".qxw");
    autosave.append(".autosave.qxw");

    QFileInfo copy(autosave), show(showFile);
    if (showFile.isEmpty() || copy.exists() == false)
        return;

    /* Always moved out of the way, so that a clean exit of this session does not delete it.
     * It is only offered when it is newer than the show */
    QDir().mkpath(show.absoluteDir().filePath(KCopiesFolder));
    QString name = QString("%1 %2%3.qxw").arg(show.completeBaseName(),
                                               copy.lastModified().toString("yyyy-MM-dd HHmmss"), KRecoveredMarker);
    QString target = QDir(show.absoluteDir().filePath(KCopiesFolder)).filePath(name);
    QFile::remove(target);
    if (QFile::rename(autosave, target) == false)
        return;

    if (copy.lastModified() > show.lastModified())
    {
        m_recoveredCopy = target;
        m_recoveredFor = showFile;
        m_recoveredTime = copy.lastModified().toString("yyyy-MM-dd HH:mm");
        emit recoveredChanged();
    }
}

void SafetyNet::dismissRecovered()
{
    m_recoveredCopy.clear();
    m_recoveredFor.clear();
    m_recoveredTime.clear();
    emit recoveredChanged();
}

void SafetyNet::useRecovered()
{
    const QString copy = m_recoveredCopy;
    const QString showFile = m_recoveredFor;
    dismissRecovered();

    if (copy.isEmpty() || showFile.isEmpty() || showFile != m_app->fileName())
        return;

    /* the saved show is kept as well, then the recovered copy takes its place */
    QFileInfo show(showFile);
    QString keep = QDir(show.absoluteDir().filePath(KCopiesFolder))
                       .filePath(QString("%1 %2 before recovery.qxw").arg(show.completeBaseName(),
                                         QDateTime::currentDateTime().toString("yyyy-MM-dd HHmmss")));
    if (QFile::copy(showFile, keep) == false)
    {
        emit notice(tr("The saved show could not be copied, so nothing was changed. The recovered copy is in \"%1\".").arg(KCopiesFolder));
        return;
    }

    QFile source(copy);
    if (source.open(QIODevice::ReadOnly) == false)
        return;
    const QByteArray data = source.readAll();
    source.close();

    QSaveFile out(showFile);
    if (out.open(QIODevice::WriteOnly) == false || out.write(data) != data.size() || out.commit() == false)
    {
        emit notice(tr("The recovered copy could not be put in place. It is in \"%1\".").arg(KCopiesFolder));
        return;
    }

    /* opening the show tears the screens down: let the touch that asked for this finish first */
    QTimer::singleShot(0, this, [this, showFile]() { m_app->loadWorkspace(showFile); });
}

/*********************************************************************
 * The keeper's setup of the service screen
 *********************************************************************/

QString SafetyNet::applyServicePages(QVariantList openPages, QString PIN)
{
    const bool wasModified = m_doc->isModified();

    QString problem = m_vc->setServicePages(openPages, PIN);
    if (problem.isEmpty() == false)
        return problem;

    /* into the show file at once, and only the PINs */
    const QString showFile = m_app->fileName();
    if (showFile.isEmpty() || showFile.endsWith(".gz") || QFile::exists(showFile) == false)
        return tr("The PINs are set. This show has no file yet: save it from the Actions menu to keep them.");

    QFile file(showFile);
    if (file.open(QIODevice::ReadOnly) == false)
        return tr("The PINs are set, but the show file cannot be read. Save the show from the Actions menu.");
    const QByteArray before = file.readAll();
    file.close();

    QString error, dtdName;
    XmlNodePtr root = ShowUpdates::readXml(before, error, &dtdName);
    QList<XmlNode *> pages;
    if (root.isNull() == false)
        pages = ShowUpdates::select(root, "VirtualConsole/Frame", error);
    if (root.isNull() || pages.count() != m_vc->pagesCount())
        return tr("The PINs are set, but the pages in the show file are not the ones on screen. Save the show from the Actions menu.");

    for (int i = 0; i < pages.count(); i++)
    {
        XmlNode *page = pages.at(i);
        for (int c = page->children.count() - 1; c >= 0; c--)
        {
            if (page->children.at(c)->name == "PIN")
                page->children.removeAt(c);
        }
        int pin = m_vc->page(i)->PIN();
        if (pin != 0)
        {
            XmlNodePtr node(new XmlNode);
            node->name = "PIN";
            node->text = VCFrame::encryptedPIN(pin);
            node->parent = page;
            page->children.append(node);
        }
    }

    const QByteArray after = ShowUpdates::writeXml(root, dtdName);
    QDir().mkpath(copiesFolder());
    QString copyName = QString("%1 %2 before PIN.qxw").arg(QFileInfo(showFile).completeBaseName(),
                                                           QDateTime::currentDateTime().toString("yyyy-MM-dd HHmmss"));
    QFile::copy(showFile, QDir(copiesFolder()).filePath(copyName));

    QSaveFile out(showFile);
    if (out.open(QIODevice::WriteOnly) == false || out.write(after) != after.size() || out.commit() == false)
        return tr("The PINs are set, but the show file could not be written. Save the show from the Actions menu.");

    if (wasModified == false)
        m_doc->resetModified();

    return QString();
}

/*********************************************************************
 * Practice
 *********************************************************************/

bool SafetyNet::practice() const
{
    return m_practice;
}

bool SafetyNet::practiceEnding() const
{
    return m_practiceEnding;
}

void SafetyNet::holdOutputs(bool hold)
{
    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    for (Universe *universe : universes)
    {
        for (int i = 0; i < universe->outputPatchesCount(); i++)
        {
            OutputPatch *patch = universe->outputPatch(i);
            if (patch != nullptr)
                patch->setPaused(hold);
        }
    }
}

int SafetyNet::heldOutputs() const
{
    int count = 0;
    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    for (Universe *universe : universes)
    {
        for (int i = 0; i < universe->outputPatchesCount(); i++)
        {
            OutputPatch *patch = universe->outputPatch(i);
            if (patch != nullptr && patch->paused())
                count++;
        }
    }
    return count;
}

QList<QByteArray> SafetyNet::outputPicture() const
{
    QList<QByteArray> picture;
    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    for (Universe *universe : universes)
        picture << QByteArray(*universe->postGMValues());
    return picture;
}

void SafetyNet::startPractice()
{
    if (m_practice)
        return;

    /* the outputs first: from here on the stage does not change */
    holdOutputs(true);

    /* whoever holds take-overs of its own (the stage map) remembers them, to put them back at the end */
    emit externalRelease(QStringLiteral("practice:start"));

    m_practiceState = captureState();
    m_practicePicture = outputPicture();
    m_practiceBefore.clear();
    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    for (Universe *universe : universes)
        m_practiceBefore << universe->preGMValues();
    m_practicePutBackDone = false;
    m_practice = true;
    m_practiceEnding = false;
    m_undo.clear();
    m_sinceTouch.invalidate();
    emit undoChanged();
    m_practiceIdle.start();
    emit practiceChanged();
}

void SafetyNet::endPractice()
{
    if (m_practice == false || m_practiceEnding)
        return;

    m_practiceIdle.stop();

    /* the console goes back to where it was while the outputs are still held... */
    m_practiceEnding = true;
    emit practiceChanged();

    emit externalRelease(QStringLiteral("practice:end"));
    restoreState(m_practiceState);
    m_undo.clear();
    m_sinceTouch.invalidate();
    emit undoChanged();
    refresh();

    /* ...and the outputs are let go when the signal is the held picture again, or stands
     * still: a cue that was put back fades in first, unseen */
    m_practiceLast.clear();
    m_practiceStable = 0;
    m_practiceEndTimer.start();
    m_practiceRelease.start();
}

QList<SceneValue> SafetyNet::practiceLeftovers() const
{
    QList<SceneValue> values;
    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    for (int u = 0; u < qMin(universes.count(), m_practiceBefore.count()); u++)
    {
        const QByteArray now = universes.at(u)->preGMValues();
        const QByteArray &before = m_practiceBefore.at(u);
        for (int a = 0; a < qMin(now.size(), before.size()); a++)
        {
            if (now.at(a) == before.at(a))
                continue;

            Fixture *fixture = m_doc->fixture(m_doc->fixtureForAddress(quint32((u << 9) | a)));
            if (fixture == nullptr)
                continue;
            quint32 channel = quint32(a) - fixture->address();

            /* a level that the highest of its sources decides goes back with those sources (the
             * console was put back); only a channel that keeps what was last written needs writing */
            if (universes.at(u)->channelCapabilities(ushort(a)) & Universe::HTP)
                continue;
            values << SceneValue(fixture->id(), channel, uchar(before.at(a)));
        }
    }
    return values;
}

void SafetyNet::checkPracticeRelease()
{
    const QList<QByteArray> now = outputPicture();

    bool back = now == m_practicePicture;
    if (now == m_practiceLast)
        m_practiceStable++;
    else
        m_practiceStable = 0;
    m_practiceLast = now;

    /* The console is back and its fades have run out (the signal stands still), but a cue that ran
     * in Practice has left colours and beams where it put them: those are written back, once */
    bool still = m_practiceStable >= 12 && m_practiceEndTimer.elapsed() > 1500;
    if (back == false && still && m_practicePutBackDone == false)
    {
        m_practicePutBackDone = true;
        const QList<SceneValue> leftovers = practiceLeftovers();
        if (leftovers.isEmpty() == false)
        {
            QMutexLocker locker(&m_putBackMutex);
            m_putBack = leftovers;
            m_putBackState = 1;
            m_practiceStable = 0;
            return;
        }
    }

    /* let go when the signal is the held picture again; or, failing that, when it has stood still
     * since the writing back (a picture taken in the middle of a fade is never met again); or
     * after twenty seconds at most */
    bool giveUp = m_practicePutBackDone && still && m_practiceEndTimer.elapsed() > 4000;
    if (back == false && giveUp == false && m_practiceEndTimer.elapsed() < 20000)
        return;

    m_practiceRelease.stop();
    {
        QMutexLocker locker(&m_putBackMutex);
        if (m_putBackState != 0)
            m_putBackState = 3;
    }
    holdOutputs(false);
    m_practice = false;
    m_practiceEnding = false;
    m_practicePicture.clear();
    m_practiceBefore.clear();
    m_practiceLast.clear();
    emit practiceChanged();
}

void SafetyNet::writeDMX(MasterTimer *timer, QList<Universe *> universes)
{
    Q_UNUSED(timer)

    QMutexLocker locker(&m_putBackMutex);
    if (m_putBackState == 1)
    {
        for (const SceneValue &scv : std::as_const(m_putBack))
        {
            Fixture *fixture = m_doc->fixture(scv.fxi);
            if (fixture == nullptr || fixture->universe() >= quint32(universes.count()))
                continue;

            quint32 universe = fixture->universe();
            QSharedPointer<GenericFader> fader = m_putBackFaders.value(universe, QSharedPointer<GenericFader>());
            if (fader.isNull())
            {
                fader = universes[universe]->requestFader();
                m_putBackFaders[universe] = fader;
            }
            FadeChannel *fc = fader->getChannelFader(m_doc, universes[universe], scv.fxi, scv.channel);
            if (fc->universe() == Universe::invalid())
            {
                fader->remove(fc);
                continue;
            }
            fc->setStart(scv.value);
            fc->setCurrent(scv.value);
            fc->setTarget(scv.value);
            fc->setFadeTime(0);
            fc->setReady(false);
            fc->setElapsed(0);
        }
        m_putBack.clear();
        m_putBackState = 2;
    }
    else if (m_putBackState == 3)
    {
        /* the values stay where they were written: these channels keep the last value they got */
        for (QSharedPointer<GenericFader> &fader : m_putBackFaders)
        {
            if (fader.isNull() == false)
                fader->requestDelete();
        }
        m_putBackFaders.clear();
        m_putBackState = 0;
    }
}

bool SafetyNet::storeBlocked()
{
    if (m_practice == false)
        return false;
    emit notice(tr("Practice: nothing is stored"));
    return true;
}
