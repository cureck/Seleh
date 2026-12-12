/*
  Selah
  selahbuilds.cpp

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
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSettings>
#include <QDateTime>
#include <QDebug>
#include <QFile>

#include "selahbuilds.h"

/* The build job passes these in. A build made by hand has neither, and does not look for news */
#ifndef SELAH_BUILD_TIME
  #define SELAH_BUILD_TIME 0
#endif
#ifndef SELAH_BUILD_REV
  #define SELAH_BUILD_REV ""
#endif

#define KDefaultFeed     "https://api.github.com/repos/cureck/Seleh/releases?per_page=10"
#define KTagPrefix       "selah-build-"
#define KSettingSkipped  "selah/skippedBuild"
#define KFirstCheckMs    20 * 1000
#define KCheckEveryMs    6 * 60 * 60 * 1000

BuildNotice::BuildNotice(QObject *parent)
    : QObject(parent)
    , m_network(nullptr)
    , m_feed(QUrl(KDefaultFeed))
    , m_ownTime(SELAH_BUILD_TIME)
    , m_ownRev(SELAH_BUILD_REV)
    , m_available(false)
{
    /* for the tests: another list of builds, and the age this build pretends to have */
    QByteArray feed = qgetenv("SELAH_BUILD_FEED");
    if (feed.isEmpty() == false)
    {
        m_feed = QUrl::fromUserInput(QString::fromUtf8(feed));
        if (qEnvironmentVariableIsSet("SELAH_BUILD_TIME"))
            m_ownTime = qgetenv("SELAH_BUILD_TIME").toLongLong();
    }

    connect(&m_timer, &QTimer::timeout, this, &BuildNotice::check);
}

bool BuildNotice::available() const
{
    return m_available;
}

QString BuildNotice::title() const
{
    return m_title;
}

QString BuildNotice::notes() const
{
    return m_notes;
}

QString BuildNotice::thisBuild() const
{
    if (m_ownTime <= 0)
        return tr("a build made by hand");
    return tr("%1, built %2").arg(m_ownRev, QDateTime::fromSecsSinceEpoch(m_ownTime).toString("yyyy-MM-dd"));
}

void BuildNotice::start()
{
    /* a build that does not know its own age cannot tell what is newer */
    if (m_ownTime <= 0)
        return;

    /* a test run stays off the network unless it brings its own list of builds */
    if (QCoreApplication::arguments().contains("--selftest") && qEnvironmentVariableIsSet("SELAH_BUILD_FEED") == false)
        return;

    QTimer::singleShot(m_feed.isLocalFile() ? 1500 : KFirstCheckMs, this, &BuildNotice::check);
    m_timer.start(KCheckEveryMs);
}

void BuildNotice::check()
{
    if (m_feed.isLocalFile())
    {
        QFile file(m_feed.toLocalFile());
        if (file.open(QIODevice::ReadOnly))
            readFeed(file.readAll());
        return;
    }

    if (m_network == nullptr)
        m_network = new QNetworkAccessManager(this);

    QNetworkRequest request(m_feed);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Selah");
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(15000);

    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
    {
        /* no network at the desk is normal: say nothing */
        if (reply->error() == QNetworkReply::NoError)
            readFeed(reply->readAll());
        reply->deleteLater();
    });
}

void BuildNotice::readFeed(const QByteArray &data)
{
    static const QRegularExpression marker("<!--\\s*selah\\s*(\\{.*?\\})\\s*-->");

    qint64 newestTime = m_ownTime;
    bool found = false;
    QString title, notes, rev;
    QUrl page;

    const QJsonArray releases = QJsonDocument::fromJson(data).array();
    for (const QJsonValue &value : releases)
    {
        QJsonObject release = value.toObject();
        if (release.value("draft").toBool() || release.value("tag_name").toString().startsWith(KTagPrefix) == false)
            continue;

        /* only pages of the project itself are ever opened */
        if (QUrl(release.value("html_url").toString()).host() != "github.com")
            continue;

        QString body = release.value("body").toString();
        QRegularExpressionMatch match = marker.match(body);
        if (match.hasMatch() == false)
            continue;

        QJsonObject facts = QJsonDocument::fromJson(match.captured(1).toUtf8()).object();
        qint64 time = qint64(facts.value("time").toDouble());
        if (time <= newestTime)
            continue;

        newestTime = time;
        found = true;
        title = release.value("name").toString(release.value("tag_name").toString());
        rev = facts.value("rev").toString();
        page = QUrl(release.value("html_url").toString());
        notes = body;
        notes.remove(marker);
        notes = notes.trimmed();
    }

    if (found && QSettings().value(KSettingSkipped).toString() == rev && rev.isEmpty() == false)
        found = false;

    if (found != m_available || title != m_title)
    {
        m_available = found;
        m_title = found ? title : QString();
        m_notes = found ? notes : QString();
        m_rev = found ? rev : QString();
        m_page = found ? page : QUrl();
        emit changed();
    }
}

void BuildNotice::openDownload()
{
    if (m_available && m_page.isValid())
        QDesktopServices::openUrl(m_page);
}

void BuildNotice::skipThisBuild()
{
    if (m_rev.isEmpty() == false)
        QSettings().setValue(KSettingSkipped, m_rev);
    m_available = false;
    emit changed();
}
