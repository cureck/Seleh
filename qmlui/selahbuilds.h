/*
  Selah
  selahbuilds.h

  Modified for Selah (2026): new file.

  Says when a newer build of Selah has been made by the build workflow. It
  only says so and opens the page of that build when asked: Selah never
  downloads or installs anything by itself.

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

#ifndef SELAHBUILDS_H
#define SELAHBUILDS_H

#include <QObject>
#include <QTimer>
#include <QUrl>

class QNetworkAccessManager;

class BuildNotice : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString notes READ notes NOTIFY changed)
    Q_PROPERTY(QString thisBuild READ thisBuild CONSTANT)

public:
    BuildNotice(QObject *parent = nullptr);

    bool available() const;
    QString title() const;
    QString notes() const;

    /** What this build calls itself: its revision and the day it was built */
    QString thisBuild() const;

    /** Start looking: once shortly after the start, then every few hours */
    void start();

    /** Look now */
    Q_INVOKABLE void check();

    /** Open the page the newer build can be downloaded from */
    Q_INVOKABLE void openDownload();

    /** Do not mention this build again */
    Q_INVOKABLE void skipThisBuild();

    /** Work through a list of builds (the JSON GitHub gives for the runs of a workflow) */
    void readFeed(const QByteArray &data);

signals:
    void changed();

private:
    QNetworkAccessManager *m_network;
    QTimer m_timer;
    QUrl m_feed;
    qint64 m_ownTime;
    QString m_ownRev;

    bool m_available;
    QString m_title;
    QString m_notes;
    QString m_rev;
    QUrl m_page;
};

#endif // SELAHBUILDS_H
