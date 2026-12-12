/*
  Selah
  showupdates.h

  Modified for Selah (2026): new file.

  Show updates: small scripts that change a show file in place, so that a
  change made elsewhere does not mean swapping the whole show for another.

  A script is a JSON file next to the show, "<show name>.update<anything>.json"
  or "<any name>.showupdate.json".
  Selah never applies one by itself: it says an update is ready and applies it
  when asked. Before anything is written, the show is copied to the folder
  "Selah copies" next to it. If the changed show does not load, the copy is
  put back.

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

#ifndef SHOWUPDATES_H
#define SHOWUPDATES_H

#include <QXmlStreamAttributes>
#include <QSharedPointer>
#include <QVariantList>
#include <QJsonObject>
#include <QObject>
#include <QHash>

class App;
class Doc;

/** One element of a show file, kept as plainly as it is written */
struct XmlNode
{
    QString name;
    QList<QPair<QString, QString> > attributes;
    QString text;
    QList<QSharedPointer<XmlNode> > children;
    XmlNode *parent = nullptr;

    QString attribute(const QString &key) const;
    void setAttribute(const QString &key, const QString &value);
};

typedef QSharedPointer<XmlNode> XmlNodePtr;

class ShowUpdates : public QObject
{
    Q_OBJECT

    /** The updates that wait for this show: a list of maps with id, title, notes, file */
    Q_PROPERTY(QVariantList pending READ pending NOTIFY pendingChanged)
    Q_PROPERTY(int pendingCount READ pendingCount NOTIFY pendingChanged)
    /** What the last "apply" did, in a sentence or two */
    Q_PROPERTY(QString lastResult READ lastResult NOTIFY lastResultChanged)
    Q_PROPERTY(bool lastFailed READ lastFailed NOTIFY lastResultChanged)

public:
    ShowUpdates(App *app, Doc *doc, QObject *parent = nullptr);

    QVariantList pending() const;
    int pendingCount() const;
    QString lastResult() const;
    bool lastFailed() const;

    /** Look next to $fileName for updates that have not been applied */
    void setShowFile(const QString &fileName);

    /** Apply every pending update, oldest name first. Stops at the first that fails */
    Q_INVOKABLE void applyAll();

    /** Look again (a script may have arrived since the show was opened) */
    Q_INVOKABLE void refresh();

    /*********************************************************************
     * The engine, usable without the app (and by the tests)
     *********************************************************************/
public:
    /** Read a show file (or any XML) into a tree. Returns null and fills $error on failure */
    static XmlNodePtr readXml(const QByteArray &data, QString &error, QString *dtdName = nullptr);

    /** Write a tree as QLC+ writes a workspace */
    static QByteArray writeXml(const XmlNodePtr &root, const QString &dtdName);

    /** Every node that matches $path, counted from $root.
     *  "Engine/Function[@ID="16"]", "//Button[@Caption="Go"]", "Fixture[ID="21"]", "Step[2]" */
    static QList<XmlNode *> select(const XmlNodePtr &root, const QString &path, QString &error);

    /** Apply the script to the tree. Nothing is half done: on failure the caller drops the tree */
    static bool applyScript(const XmlNodePtr &root, const QJsonObject &script, QString &error);

signals:
    void pendingChanged();
    void lastResultChanged();
    /** Updates are waiting and the show has just been opened */
    void updatesWaiting();

private:
    bool applyOne(const QVariantMap &update, QString &message);
    QString copiesFolder() const;
    QString stateFile() const;
    QStringList appliedIds() const;
    void recordApplied(const QVariantMap &update, const QString &copy);
    void setLastResult(const QString &text, bool failed);

private:
    App *m_app;
    Doc *m_doc;
    QString m_showFile;
    QVariantList m_pending;
    QString m_lastResult;
    bool m_lastFailed;
    bool m_busy;
};

#endif // SHOWUPDATES_H
