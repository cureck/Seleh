/*
  Selah
  showupdates.cpp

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

#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QJsonDocument>
#include <QJsonArray>
#include <QSaveFile>
#include <QDateTime>
#include <QFileInfo>
#include <QDebug>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QSet>

#include "showupdates.h"
#include "function.h"
#include "app.h"
#include "doc.h"

#define KUpdatePattern  QStringLiteral(".update*.json")
#define KStateSuffix    QStringLiteral(".updates.json")
#define KCopiesFolder   QStringLiteral("Selah copies")

/*********************************************************************
 * XmlNode
 *********************************************************************/

QString XmlNode::attribute(const QString &key) const
{
    for (const QPair<QString, QString> &pair : attributes)
    {
        if (pair.first == key)
            return pair.second;
    }
    return QString();
}

void XmlNode::setAttribute(const QString &key, const QString &value)
{
    for (QPair<QString, QString> &pair : attributes)
    {
        if (pair.first == key)
        {
            pair.second = value;
            return;
        }
    }
    attributes.append(qMakePair(key, value));
}

/*********************************************************************
 * Reading and writing
 *********************************************************************/

XmlNodePtr ShowUpdates::readXml(const QByteArray &data, QString &error, QString *dtdName)
{
    QXmlStreamReader reader(data);
    /* names and attributes are kept exactly as written, "xmlns" included */
    reader.setNamespaceProcessing(false);

    XmlNodePtr root;
    XmlNode *current = nullptr;

    while (reader.atEnd() == false)
    {
        switch (reader.readNext())
        {
            case QXmlStreamReader::DTD:
                if (dtdName != nullptr)
                    *dtdName = reader.dtdName().toString();
            break;
            case QXmlStreamReader::StartElement:
            {
                XmlNodePtr node(new XmlNode);
                node->name = reader.qualifiedName().toString();
                const QXmlStreamAttributes attributes = reader.attributes();
                for (const QXmlStreamAttribute &attribute : attributes)
                    node->attributes.append(qMakePair(attribute.qualifiedName().toString(), attribute.value().toString()));
                node->parent = current;
                if (current == nullptr)
                {
                    if (root.isNull() == false)
                    {
                        error = tr("more than one top element");
                        return XmlNodePtr();
                    }
                    root = node;
                }
                else
                {
                    current->children.append(node);
                }
                current = node.data();
            }
            break;
            case QXmlStreamReader::Characters:
                if (current != nullptr && reader.isWhitespace() == false)
                    current->text += reader.text().toString();
            break;
            case QXmlStreamReader::EndElement:
                if (current != nullptr)
                    current = current->parent;
            break;
            default:
            break;
        }
    }

    if (reader.hasError())
    {
        error = tr("line %1: %2").arg(reader.lineNumber()).arg(reader.errorString());
        return XmlNodePtr();
    }
    if (root.isNull())
        error = tr("the file is empty");

    return root;
}

static void writeNode(QXmlStreamWriter &writer, const XmlNode *node)
{
    writer.writeStartElement(node->name);
    for (const QPair<QString, QString> &pair : node->attributes)
        writer.writeAttribute(pair.first, pair.second);
    if (node->text.isEmpty() == false)
        writer.writeCharacters(node->text);
    for (const XmlNodePtr &child : node->children)
        writeNode(writer, child.data());
    writer.writeEndElement();
}

QByteArray ShowUpdates::writeXml(const XmlNodePtr &root, const QString &dtdName)
{
    QByteArray data;
    QXmlStreamWriter writer(&data);
    writer.setAutoFormatting(true);
    writer.setAutoFormattingIndent(1);
    writer.writeStartDocument();
    if (dtdName.isEmpty() == false)
        writer.writeDTD(QString("<!DOCTYPE %1>").arg(dtdName));
    writeNode(writer, root.data());
    writer.writeEndDocument();

    return data;
}

/*********************************************************************
 * Paths
 *********************************************************************/

namespace
{
    struct Predicate
    {
        enum Kind { Attribute, Child, Text, Index } kind = Attribute;
        QString key;
        QString value;
        int index = 0;
    };

    struct Step
    {
        QString name;
        bool anyDepth = false;
        QList<Predicate> predicates;
    };

    /** Split a path into steps. A "/" inside quotes or brackets belongs to a value */
    bool parsePath(const QString &path, QList<Step> &steps, QString &error)
    {
        int pos = 0;
        const int length = path.length();
        bool anyDepth = false;

        while (pos < length)
        {
            if (path.at(pos) == '/')
            {
                if (pos + 1 < length && path.at(pos + 1) == '/')
                {
                    anyDepth = true;
                    pos += 2;
                }
                else
                {
                    pos++;
                }
                continue;
            }

            Step step;
            step.anyDepth = anyDepth;
            anyDepth = false;

            int start = pos;
            while (pos < length && path.at(pos) != '/' && path.at(pos) != '[')
                pos++;
            step.name = path.mid(start, pos - start).trimmed();
            if (step.name.isEmpty())
            {
                error = QObject::tr("a step of the path \"%1\" has no name").arg(path);
                return false;
            }

            while (pos < length && path.at(pos) == '[')
            {
                pos++;
                Predicate predicate;
                int keyStart = pos;
                while (pos < length && path.at(pos) != '=' && path.at(pos) != ']')
                    pos++;
                if (pos >= length)
                {
                    error = QObject::tr("\"[\" is not closed in the path \"%1\"").arg(path);
                    return false;
                }
                QString key = path.mid(keyStart, pos - keyStart).trimmed();

                if (path.at(pos) == ']')
                {
                    bool ok = false;
                    predicate.kind = Predicate::Index;
                    predicate.index = key.toInt(&ok);
                    if (ok == false || predicate.index < 1)
                    {
                        error = QObject::tr("\"[%1]\" is not a position in the path \"%2\"").arg(key, path);
                        return false;
                    }
                    pos++;
                }
                else
                {
                    pos++; // the "="
                    if (pos >= length || (path.at(pos) != '"' && path.at(pos) != '\''))
                    {
                        error = QObject::tr("a value must be in quotes in the path \"%1\"").arg(path);
                        return false;
                    }
                    QChar quote = path.at(pos++);
                    int valueStart = pos;
                    while (pos < length && path.at(pos) != quote)
                        pos++;
                    if (pos >= length)
                    {
                        error = QObject::tr("a quote is not closed in the path \"%1\"").arg(path);
                        return false;
                    }
                    predicate.value = path.mid(valueStart, pos - valueStart);
                    pos++;
                    if (pos >= length || path.at(pos) != ']')
                    {
                        error = QObject::tr("\"]\" is missing in the path \"%1\"").arg(path);
                        return false;
                    }
                    pos++;

                    if (key.startsWith('@'))
                    {
                        predicate.kind = Predicate::Attribute;
                        predicate.key = key.mid(1);
                    }
                    else if (key == "text()")
                    {
                        predicate.kind = Predicate::Text;
                    }
                    else
                    {
                        predicate.kind = Predicate::Child;
                        predicate.key = key;
                    }
                }
                step.predicates.append(predicate);
            }

            steps.append(step);
        }

        if (steps.isEmpty())
        {
            error = QObject::tr("the path is empty");
            return false;
        }
        return true;
    }

    bool matches(const XmlNode *node, const Step &step)
    {
        if (step.name != "*" && node->name != step.name)
            return false;

        for (const Predicate &predicate : step.predicates)
        {
            switch (predicate.kind)
            {
                case Predicate::Attribute:
                {
                    bool found = false;
                    for (const QPair<QString, QString> &pair : node->attributes)
                    {
                        if (pair.first == predicate.key && pair.second == predicate.value)
                            found = true;
                    }
                    if (found == false)
                        return false;
                }
                break;
                case Predicate::Child:
                {
                    bool found = false;
                    for (const XmlNodePtr &child : node->children)
                    {
                        if (child->name == predicate.key && child->text == predicate.value)
                            found = true;
                    }
                    if (found == false)
                        return false;
                }
                break;
                case Predicate::Text:
                    if (node->text != predicate.value)
                        return false;
                break;
                case Predicate::Index:
                break;
            }
        }
        return true;
    }

    void collectDescendants(XmlNode *node, QList<XmlNode *> &list)
    {
        for (const XmlNodePtr &child : std::as_const(node->children))
        {
            list.append(child.data());
            collectDescendants(child.data(), list);
        }
    }

    QList<XmlNode *> selectFrom(const QList<XmlNode *> &starts, const QList<Step> &steps)
    {
        QList<XmlNode *> current = starts;

        for (const Step &step : steps)
        {
            QList<XmlNode *> next;
            for (XmlNode *node : std::as_const(current))
            {
                QList<XmlNode *> candidates;
                if (step.anyDepth)
                {
                    collectDescendants(node, candidates);
                }
                else
                {
                    for (const XmlNodePtr &child : std::as_const(node->children))
                        candidates.append(child.data());
                }

                QList<XmlNode *> matched;
                for (XmlNode *candidate : std::as_const(candidates))
                {
                    if (matches(candidate, step))
                        matched.append(candidate);
                }

                /* a position picks one of the matches under the same parent */
                for (const Predicate &predicate : step.predicates)
                {
                    if (predicate.kind != Predicate::Index)
                        continue;
                    if (predicate.index <= matched.count())
                        matched = QList<XmlNode *>() << matched.at(predicate.index - 1);
                    else
                        matched.clear();
                }

                for (XmlNode *match : std::as_const(matched))
                {
                    if (next.contains(match) == false)
                        next.append(match);
                }
            }
            current = next;
        }

        return current;
    }

    /** Replace every ${NAME} in the strings of a JSON value */
    QJsonValue substitute(const QJsonValue &value, const QHash<QString, QString> &variables)
    {
        if (value.isString())
        {
            QString text = value.toString();
            for (auto it = variables.constBegin(); it != variables.constEnd(); ++it)
                text.replace(QString("${%1}").arg(it.key()), it.value());
            return text;
        }
        if (value.isArray())
        {
            QJsonArray array;
            const QJsonArray source = value.toArray();
            for (const QJsonValue &item : source)
                array.append(substitute(item, variables));
            return array;
        }
        if (value.isObject())
        {
            QJsonObject object;
            const QJsonObject source = value.toObject();
            for (auto it = source.constBegin(); it != source.constEnd(); ++it)
                object.insert(it.key(), substitute(it.value(), variables));
            return object;
        }
        return value;
    }

    /** The elements of a piece of XML written in a script */
    QList<XmlNodePtr> parseFragment(const QString &xml, QString &error)
    {
        XmlNodePtr wrapper = ShowUpdates::readXml(QString("<fragment>%1</fragment>").arg(xml).toUtf8(), error);
        if (wrapper.isNull())
            return QList<XmlNodePtr>();
        for (const XmlNodePtr &child : std::as_const(wrapper->children))
            child->parent = nullptr;
        return wrapper->children;
    }

    const QStringList KWidgetTags = { "Frame", "SoloFrame", "Button", "Slider", "Label", "CueList", "XYPad",
                                      "Clock", "AudioTriggers", "Animation", "SpeedDial" };
}

QList<XmlNode *> ShowUpdates::select(const XmlNodePtr &root, const QString &path, QString &error)
{
    QList<Step> steps;
    if (parsePath(path, steps, error) == false)
        return QList<XmlNode *>();
    return selectFrom(QList<XmlNode *>() << root.data(), steps);
}

/*********************************************************************
 * A script
 *********************************************************************/

bool ShowUpdates::applyScript(const XmlNodePtr &root, const QJsonObject &script, QString &error)
{
    QHash<QString, QString> variables;
    QHash<QString, QSet<int> > allocated;

    /* Values worked out from the show as it is: free ids, ids of things found by name */
    const QJsonArray vars = script.value("vars").toArray();
    for (const QJsonValue &varValue : vars)
    {
        QJsonObject var = substitute(varValue, variables).toObject();
        QString name = var.value("name").toString();
        if (name.isEmpty())
        {
            error = tr("a variable has no name");
            return false;
        }

        if (var.contains("alloc"))
        {
            QString kind = var.value("alloc").toString();
            QSet<int> used = allocated.value(kind);
            QString pathError;
            if (kind == "function")
            {
                const QList<XmlNode *> nodes = select(root, "Engine/Function", pathError);
                for (XmlNode *node : nodes)
                    used.insert(node->attribute("ID").toInt());
            }
            else if (kind == "fixturegroup")
            {
                const QList<XmlNode *> nodes = select(root, "Engine/FixtureGroup", pathError);
                for (XmlNode *node : nodes)
                    used.insert(node->attribute("ID").toInt());
            }
            else if (kind == "widget")
            {
                const QList<XmlNode *> nodes = select(root, "VirtualConsole//*", pathError);
                for (XmlNode *node : nodes)
                {
                    if (KWidgetTags.contains(node->name) && node->attribute("ID").isEmpty() == false)
                        used.insert(node->attribute("ID").toInt());
                }
            }
            else
            {
                error = tr("\"%1\" is not something an id can be made for").arg(kind);
                return false;
            }

            /* above everything in use, so that nothing that points at an old id is taken over */
            int id = var.value("from").toInt(0);
            for (int usedId : std::as_const(used))
                id = qMax(id, usedId + 1);
            used.insert(id);
            allocated[kind] = used;
            variables[name] = QString::number(id);
        }
        else if (var.contains("find"))
        {
            QString pathError;
            const QList<XmlNode *> nodes = select(root, var.value("find").toString(), pathError);
            if (pathError.isEmpty() == false)
            {
                error = pathError;
                return false;
            }
            if (nodes.count() != 1)
            {
                error = var.value("message").toString(
                    tr("\"%1\" was expected once in the show and is there %2 time(s)")
                        .arg(var.value("find").toString()).arg(nodes.count()));
                return false;
            }
            if (var.contains("attr"))
                variables[name] = nodes.first()->attribute(var.value("attr").toString());
            else
                variables[name] = nodes.first()->text;
        }
        else if (var.contains("value"))
        {
            variables[name] = var.value("value").toVariant().toString();
        }
        else
        {
            error = tr("the variable \"%1\" has nothing to work out").arg(name);
            return false;
        }
    }

    const QJsonArray ops = script.value("ops").toArray();
    if (ops.isEmpty())
    {
        /* a script may only bring files that sit next to the show */
        if (script.value("sidecars").toArray().isEmpty())
        {
            error = tr("the update holds no change");
            return false;
        }
        return true;
    }

    int number = 0;
    for (const QJsonValue &opValue : ops)
    {
        number++;
        QJsonObject op = substitute(opValue, variables).toObject();
        QString kind = op.value("op").toString();
        QString where = tr("change %1 (%2)").arg(number).arg(kind);
        QString pathError;

        QString path = op.value(kind == "insert" ? "into" : "at").toString();
        QList<XmlNode *> nodes = select(root, path, pathError);
        if (pathError.isEmpty() == false)
        {
            error = QString("%1: %2").arg(where, pathError);
            return false;
        }

        if (kind == "require")
        {
            int count = nodes.count();
            bool ok = true;
            if (op.contains("count"))
                ok = count == op.value("count").toInt();
            else
                ok = count >= op.value("min").toInt(1) && count <= op.value("max").toInt(INT_MAX);
            if (ok == false)
            {
                error = op.value("message").toString(
                    tr("%1: \"%2\" is in the show %3 time(s), which is not what this update was written for")
                        .arg(where, path).arg(count));
                return false;
            }
        }
        else if (kind == "insert")
        {
            if (nodes.count() != 1)
            {
                error = tr("%1: the place \"%2\" was expected once and is there %3 time(s)").arg(where, path).arg(nodes.count());
                return false;
            }
            XmlNode *parent = nodes.first();
            QString fragmentError;
            QList<XmlNodePtr> fragment = parseFragment(op.value("xml").toString(), fragmentError);
            if (fragment.isEmpty())
            {
                error = tr("%1: the piece to add cannot be read (%2)").arg(where, fragmentError);
                return false;
            }

            int index = parent->children.count();
            if (op.value("at").toString() == "start")
            {
                index = 0;
            }
            else if (op.contains("before") || op.contains("after"))
            {
                bool before = op.contains("before");
                QList<Step> steps;
                QString reference = op.value(before ? "before" : "after").toString();
                if (parsePath(reference, steps, pathError) == false)
                {
                    error = QString("%1: %2").arg(where, pathError);
                    return false;
                }
                QList<XmlNode *> found = selectFrom(QList<XmlNode *>() << parent, steps);
                if (found.count() != 1 || found.first()->parent != parent)
                {
                    error = tr("%1: \"%2\" was expected once inside \"%3\"").arg(where, reference, path);
                    return false;
                }
                for (int i = 0; i < parent->children.count(); i++)
                {
                    if (parent->children.at(i).data() == found.first())
                        index = before ? i : i + 1;
                }
            }

            for (const XmlNodePtr &piece : std::as_const(fragment))
            {
                piece->parent = parent;
                parent->children.insert(index++, piece);
            }
        }
        else if (kind == "replace")
        {
            if (nodes.count() != 1 || nodes.first()->parent == nullptr)
            {
                error = tr("%1: \"%2\" was expected once and is there %3 time(s)").arg(where, path).arg(nodes.count());
                return false;
            }
            XmlNode *parent = nodes.first()->parent;
            QString fragmentError;
            QList<XmlNodePtr> fragment = parseFragment(op.value("xml").toString(), fragmentError);
            if (fragment.isEmpty())
            {
                error = tr("%1: the piece to put in cannot be read (%2)").arg(where, fragmentError);
                return false;
            }
            for (int i = 0; i < parent->children.count(); i++)
            {
                if (parent->children.at(i).data() != nodes.first())
                    continue;
                parent->children.removeAt(i);
                for (const XmlNodePtr &piece : std::as_const(fragment))
                {
                    piece->parent = parent;
                    parent->children.insert(i++, piece);
                }
                break;
            }
        }
        else if (kind == "remove")
        {
            if (nodes.isEmpty() && op.value("optional").toBool() == false)
            {
                error = tr("%1: \"%2\" is not in the show").arg(where, path);
                return false;
            }
            for (XmlNode *node : std::as_const(nodes))
            {
                XmlNode *parent = node->parent;
                if (parent == nullptr)
                    continue;
                for (int i = 0; i < parent->children.count(); i++)
                {
                    if (parent->children.at(i).data() == node)
                    {
                        parent->children.removeAt(i);
                        break;
                    }
                }
            }
        }
        else if (kind == "set")
        {
            if (nodes.isEmpty())
            {
                error = tr("%1: \"%2\" is not in the show").arg(where, path);
                return false;
            }
            for (XmlNode *node : std::as_const(nodes))
            {
                if (op.contains("attr"))
                {
                    QString attr = op.value("attr").toString();
                    if (op.value("value").isNull())
                    {
                        for (int i = 0; i < node->attributes.count(); i++)
                        {
                            if (node->attributes.at(i).first == attr)
                            {
                                node->attributes.removeAt(i);
                                break;
                            }
                        }
                    }
                    else
                    {
                        node->setAttribute(attr, op.value("value").toVariant().toString());
                    }
                }
                else if (op.contains("text"))
                {
                    node->text = op.value("text").toVariant().toString();
                }
                else
                {
                    error = tr("%1: nothing to set").arg(where);
                    return false;
                }
            }
        }
        else
        {
            error = tr("%1: this build of Selah does not know that kind of change").arg(where);
            return false;
        }
    }

    return true;
}

/*********************************************************************
 * ShowUpdates
 *********************************************************************/

ShowUpdates::ShowUpdates(App *app, Doc *doc, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_doc(doc)
    , m_lastFailed(false)
    , m_busy(false)
{
}

QVariantList ShowUpdates::pending() const
{
    return m_pending;
}

int ShowUpdates::pendingCount() const
{
    return m_pending.count();
}

QString ShowUpdates::lastResult() const
{
    return m_lastResult;
}

bool ShowUpdates::lastFailed() const
{
    return m_lastFailed;
}

void ShowUpdates::setLastResult(const QString &text, bool failed)
{
    m_lastResult = text;
    m_lastFailed = failed;
    emit lastResultChanged();
}

static QString showBaseName(const QString &showFile)
{
    QString baseName = QFileInfo(showFile).completeBaseName();
    if (baseName.endsWith(".qxw"))
        baseName.chop(4);
    return baseName;
}

QString ShowUpdates::copiesFolder() const
{
    return QFileInfo(m_showFile).absoluteDir().filePath(KCopiesFolder);
}

QString ShowUpdates::stateFile() const
{
    return QFileInfo(m_showFile).absoluteDir().filePath(showBaseName(m_showFile) + KStateSuffix);
}

QStringList ShowUpdates::appliedIds() const
{
    QStringList ids;
    QFile file(stateFile());
    if (file.open(QIODevice::ReadOnly))
    {
        const QJsonArray applied = QJsonDocument::fromJson(file.readAll()).object().value("applied").toArray();
        for (const QJsonValue &entry : applied)
            ids << entry.toObject().value("id").toString();
    }
    return ids;
}

void ShowUpdates::recordApplied(const QVariantMap &update, const QString &copy)
{
    QJsonObject state;
    QFile file(stateFile());
    if (file.open(QIODevice::ReadOnly))
    {
        state = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
    }

    QJsonArray applied = state.value("applied").toArray();
    QJsonObject entry;
    entry["id"] = update.value("id").toString();
    entry["title"] = update.value("title").toString();
    entry["when"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    entry["copy"] = copy;
    applied.append(entry);
    state["applied"] = applied;

    QSaveFile out(stateFile());
    if (out.open(QIODevice::WriteOnly))
    {
        out.write(QJsonDocument(state).toJson());
        out.commit();
    }
}

void ShowUpdates::setShowFile(const QString &fileName)
{
    m_showFile = fileName;
    refresh();

    /* said once, when the show is opened; not again after "Not now" or a failed try */
    if (m_pending.isEmpty() == false && m_busy == false)
        emit updatesWaiting();
}

void ShowUpdates::refresh()
{
    QVariantList pending;

    if (m_showFile.isEmpty() == false && m_showFile.endsWith(".gz") == false)
    {
        QDir dir = QFileInfo(m_showFile).absoluteDir();
        const QStringList applied = appliedIds();
        /* "<show name>.update<anything>.json", or any "<name>.showupdate.json" in the folder
         * (for a show that was renamed; the script's own "require" lines guard against the wrong show) */
        const QStringList files = dir.entryList(QStringList() << (showBaseName(m_showFile) + KUpdatePattern)
                                                              << QStringLiteral("*.showupdate.json"),
                                                QDir::Files, QDir::Name);
        for (const QString &name : files)
        {
            if (name.endsWith(KStateSuffix))
                continue;

            QFile file(dir.filePath(name));
            if (file.open(QIODevice::ReadOnly) == false)
                continue;

            QJsonParseError parseError;
            QJsonObject script = QJsonDocument::fromJson(file.readAll(), &parseError).object();
            QString id = script.value("id").toString();
            if (parseError.error != QJsonParseError::NoError || id.isEmpty())
            {
                qWarning() << "[ShowUpdates]" << name << "is not an update:" << parseError.errorString();
                continue;
            }
            if (applied.contains(id))
                continue;

            QVariantMap update;
            update["id"] = id;
            update["title"] = script.value("title").toString(id);
            update["notes"] = script.value("notes").toString();
            update["file"] = dir.filePath(name);
            pending << update;
        }
    }

    if (pending != m_pending)
    {
        m_pending = pending;
        emit pendingChanged();
    }

}

void ShowUpdates::applyAll()
{
    if (m_busy || m_pending.isEmpty())
        return;

    /* opening the show again tears the screens down: let the touch that asked for this finish first */
    m_busy = true;
    QTimer::singleShot(0, this, [this]()
    {
        QStringList done;
        QString failure;
        const QVariantList updates = m_pending;

        for (const QVariant &var : updates)
        {
            QString message;
            if (applyOne(var.toMap(), message) == false)
            {
                failure = message;
                break;
            }
            done << message;
        }

        m_busy = false;
        refresh();

        QString text = done.join("\n\n");
        if (failure.isEmpty() == false)
            text += (text.isEmpty() ? QString() : QString("\n\n")) + failure;
        setLastResult(text, failure.isEmpty() == false);
    });
}

bool ShowUpdates::applyOne(const QVariantMap &update, QString &message)
{
    /* a copy of the path: opening the show again clears and sets m_showFile on the way */
    const QString showPath = m_showFile;
    const QString title = update.value("title").toString();
    const QString notApplied = tr("Not applied: %1.").arg(title);
    const QString untouched = tr("The show was not changed.");

    if (m_doc->isModified())
    {
        message = QString("%1 %2 %3").arg(notApplied, tr("The show has changes that are not saved. Save it first, then apply the update."), untouched);
        return false;
    }

    /* the script */
    QFile scriptFile(update.value("file").toString());
    if (scriptFile.open(QIODevice::ReadOnly) == false)
    {
        message = QString("%1 %2 %3").arg(notApplied, tr("The update file cannot be read."), untouched);
        return false;
    }
    const QJsonObject script = QJsonDocument::fromJson(scriptFile.readAll()).object();
    scriptFile.close();

    /* the show as it is on disk */
    QFile showFile(showPath);
    if (showFile.open(QIODevice::ReadOnly) == false)
    {
        message = QString("%1 %2 %3").arg(notApplied, tr("The show file cannot be read."), untouched);
        return false;
    }
    const QByteArray before = showFile.readAll();
    showFile.close();

    QString error, dtdName;
    XmlNodePtr root = readXml(before, error, &dtdName);
    if (root.isNull())
    {
        message = QString("%1 %2 %3").arg(notApplied, tr("The show file cannot be read (%1).").arg(error), untouched);
        return false;
    }

    if (applyScript(root, script, error) == false)
    {
        message = QString("%1 %2. %3").arg(notApplied, error, untouched);
        return false;
    }

    const QByteArray after = writeXml(root, dtdName);
    if (readXml(after, error).isNull())
    {
        message = QString("%1 %2 %3").arg(notApplied, tr("The changed show would not be readable (%1).").arg(error), untouched);
        return false;
    }

    const int fixturesBefore = m_doc->fixtures().count();
    const int functionsBefore = m_doc->functions().count();
    const bool changesShow = script.value("ops").toArray().isEmpty() == false;

    /* a copy first */
    QDir().mkpath(copiesFolder());
    const QString stamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HHmmss");
    const QString copyName = QString("%1 %2 before %3.qxw").arg(showBaseName(showPath), stamp, update.value("id").toString());
    const QString copyPath = QDir(copiesFolder()).filePath(copyName);
    if (changesShow && QFile::copy(showPath, copyPath) == false)
    {
        message = QString("%1 %2 %3").arg(notApplied, tr("A copy of the show could not be made in \"%1\".").arg(copiesFolder()), untouched);
        return false;
    }

    if (changesShow)
    {
        QSaveFile out(showPath);
        if (out.open(QIODevice::WriteOnly) == false || out.write(after) != after.size() || out.commit() == false)
        {
            message = QString("%1 %2 %3").arg(notApplied, tr("The show file could not be written."), untouched);
            return false;
        }
    }

    /* files that sit next to the show (rig check questions, for one) */
    QStringList sidecarsWritten;
    const QJsonArray sidecars = script.value("sidecars").toArray();
    for (const QJsonValue &sidecarValue : sidecars)
    {
        QJsonObject sidecar = sidecarValue.toObject();
        QString suffix = sidecar.value("suffix").toString();
        if (suffix.isEmpty() || suffix.contains('/') || suffix.contains('\\') || suffix.contains(".."))
            continue;
        QString target = QFileInfo(showPath).absoluteDir().filePath(showBaseName(showPath) + suffix);
        if (QFile::exists(target))
            QFile::copy(target, QDir(copiesFolder()).filePath(QString("%1 %2 before %3%4")
                            .arg(showBaseName(showPath), stamp, update.value("id").toString(), suffix)));
        QSaveFile out(target);
        if (out.open(QIODevice::WriteOnly))
        {
            out.write(QJsonDocument(sidecar.value("content").toObject()).toJson());
            if (out.commit())
                sidecarsWritten << QFileInfo(target).fileName();
        }
    }

    if (changesShow)
    {
        /* open the changed show; if it is not what was meant, put the copy back */
        bool loaded = m_app->loadWorkspace(showPath);
        QString problem;
        if (loaded == false)
            problem = tr("the changed show did not open");
        else if (m_doc->fixtures().count() < fixturesBefore && script.value("mayRemoveFixtures").toBool() == false)
            problem = tr("lights went missing");
        else if (m_doc->functions().count() < functionsBefore && script.value("mayRemoveFunctions").toBool() == false)
            problem = tr("looks went missing");
        else
        {
            const QJsonArray names = script.value("check").toObject().value("functions").toArray();
            const QList<Function *> functions = m_doc->functions();
            for (const QJsonValue &name : names)
            {
                bool found = false;
                for (Function *function : functions)
                {
                    if (function->name() == name.toString())
                        found = true;
                }
                if (found == false)
                    problem = tr("\"%1\" is not in the show after the change").arg(name.toString());
            }
        }

        if (problem.isEmpty() == false)
        {
            QFile::remove(showPath);
            QFile::copy(copyPath, showPath);
            m_app->loadWorkspace(showPath);
            message = QString("%1 %2 %3").arg(notApplied, tr("After the change, %1.").arg(problem),
                                              tr("The show from before was put back. Nothing was lost."));
            return false;
        }
    }

    recordApplied(update, changesShow ? copyName : QString());

    /* the script has done its work: it goes to the copies folder */
    QString scriptPath = update.value("file").toString();
    QString keptScript = QDir(copiesFolder()).filePath(QString("applied %1 %2").arg(stamp, QFileInfo(scriptPath).fileName()));
    if (QFile::rename(scriptPath, keptScript) == false)
        qWarning() << "[ShowUpdates] could not move" << scriptPath;

    message = tr("Applied: %1.").arg(title);
    if (changesShow)
        message += " " + tr("The show from before is kept as \"%1\" in the folder \"%2\".").arg(copyName, KCopiesFolder);
    if (sidecarsWritten.isEmpty() == false)
        message += " " + tr("Written next to the show: %1.").arg(sidecarsWritten.join(", "));
    return true;
}
