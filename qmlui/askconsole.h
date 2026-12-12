/*
  Selah
  askconsole.h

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

#ifndef ASKCONSOLE_H
#define ASKCONSOLE_H

#include <QVariantList>
#include <QVariantMap>
#include <QObject>

class VirtualConsole;
class VCWidget;
class StageMap;
class Function;
class Doc;

/**
 * Ask the console: answers in plain words, made from the show itself.
 *
 *  - "What does this do?": what a key, fader, pad or cue list of the console
 *    does when it is touched (it is not operated while it is being asked about).
 *  - "Why is that light on?": what holds a light of the stage map right now:
 *    the map, a fader, a key, a cue, the look that comes up with the show.
 *  - "Show me how": short step-by-step guides for the things people do most.
 *    A show can bring guides of its own in "<show name>.guides.json".
 *
 * Nothing here changes the show or the stage.
 */
class AskConsole : public QObject
{
    Q_OBJECT

    /** One map per guide: title and steps (a list of texts) */
    Q_PROPERTY(QVariantList guides READ guides NOTIFY guidesChanged)

public:
    AskConsole(Doc *doc, VirtualConsole *vc, StageMap *stageMap, QObject *parent = nullptr);

    void setShowFile(const QString &fileName);

    QVariantList guides() const;

    /** What the console widget $id does: a map with title and lines (a list of texts) */
    Q_INVOKABLE QVariantMap describeWidget(quint32 id) const;

    /** Why the lights of the stage map mark $markId are on, or off: title and lines */
    Q_INVOKABLE QVariantMap whyLight(QString markId) const;

signals:
    void guidesChanged();

private:
    QString pageOf(const VCWidget *widget) const;
    QString frameOf(const VCWidget *widget) const;
    QString functionKind(const Function *function) const;

    /** Who starts the scene $sceneId: keys, cue lists, the look that comes up with the show */
    QStringList startersOf(quint32 sceneId) const;

private:
    Doc *m_doc;
    VirtualConsole *m_vc;
    StageMap *m_stageMap;
    QVariantList m_showGuides;
};

#endif // ASKCONSOLE_H
