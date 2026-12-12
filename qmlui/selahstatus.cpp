/*
  Selah
  selahstatus.cpp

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

#include "selahstatus.h"
#include "inputoutputmap.h"
#include "outputpatch.h"
#include "doc.h"

SelahStatus::SelahStatus(Doc *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
{
    m_timer.setInterval(2000);
    connect(&m_timer, &QTimer::timeout, this, &SelahStatus::refresh);
    m_timer.start();
}

QVariantList SelahStatus::items() const
{
    return m_items;
}

QStringList SelahStatus::lines() const
{
    QStringList list;
    for (const QVariant &var : m_items)
    {
        QVariantMap item = var.toMap();
        list << QString("%1: %2%3").arg(item.value("label").toString(), item.value("detail").toString(),
                                        item.value("ok").toBool() ? QString() : QString(" (check this)"));
    }
    return list;
}

void SelahStatus::refresh()
{
    InputOutputMap *ioMap = m_doc->inputOutputMap();
    QVariantList items;

    /* Outputs, sorted into "the lights" and "the wall link" (OSC) */
    struct Group { int universes = 0; QStringList plugins; QStringList outputs; bool loopback = false; };
    Group lights, wall;

    for (quint32 uni = 0; uni < ioMap->universesCount(); uni++)
    {
        for (int i = 0; i < ioMap->outputPatchesCount(uni); i++)
        {
            OutputPatch *patch = ioMap->outputPatch(uni, i);
            if (patch == nullptr || patch->isPatched() == false)
                continue;

            QString plugin = patch->pluginName();
            QString output = patch->outputName();
            /* output names read "1: 10.10.40.200": keep what follows the number */
            int colon = output.indexOf(": ");
            if (colon >= 0 && colon < 4)
                output = output.mid(colon + 2);

            Group &group = (plugin == "OSC") ? wall : lights;
            group.universes++;
            if (group.plugins.contains(plugin) == false)
                group.plugins << plugin;
            if (group.outputs.contains(output) == false)
                group.outputs << output;
            if (plugin != "OSC" && plugin != "Loopback" && output.contains("127.0.0.1"))
                group.loopback = true;
        }
    }

    QVariantMap lightsItem;
    lightsItem["label"] = tr("Lights");
    if (lights.universes == 0)
    {
        lightsItem["detail"] = tr("no output is set");
        lightsItem["ok"] = false;
    }
    else
    {
        lightsItem["detail"] = (lights.universes == 1 ? tr("%1 on %2, 1 universe") : tr("%1 on %2, %3 universes"))
                                   .arg(lights.plugins.join(" + "), lights.outputs.mid(0, 2).join(", "),
                                        QString::number(lights.universes));
        lightsItem["ok"] = lights.loopback == false;
        if (lights.loopback)
            lightsItem["detail"] = lightsItem["detail"].toString() + tr(": this computer only, the lighting network is not there");
    }
    items << lightsItem;

    if (wall.universes > 0)
    {
        QVariantMap wallItem;
        wallItem["label"] = tr("Wall link");
        wallItem["detail"] = tr("OSC to %1").arg(wall.outputs.mid(0, 2).join(", "));
        wallItem["ok"] = true;
        items << wallItem;
    }

    QVariantMap showItem;
    showItem["label"] = tr("Show");
    showItem["detail"] = m_doc->isModified() ? tr("changes not saved") : tr("saved");
    showItem["ok"] = true;
    showItem["changed"] = m_doc->isModified();
    items << showItem;

    if (items != m_items)
    {
        m_items = items;
        emit itemsChanged();
    }
}
