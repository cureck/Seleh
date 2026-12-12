/*
  Selah
  selahstatus.h

  Modified for Selah (2026): new file.

  One short line of status for the operator: are the lights patched to an
  output, is the link to the LED wall there, is the show saved.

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

#ifndef SELAHSTATUS_H
#define SELAHSTATUS_H

#include <QVariantList>
#include <QObject>
#include <QTimer>

class Doc;

class SelahStatus : public QObject
{
    Q_OBJECT

    /** A list of maps, one per status item: label, detail, ok */
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)

public:
    SelahStatus(Doc *doc, QObject *parent = nullptr);

    QVariantList items() const;

    /** The same items as plain text lines (for the rig check report) */
    QStringList lines() const;

public slots:
    void refresh();

signals:
    void itemsChanged();

private:
    Doc *m_doc;
    QTimer m_timer;
    QVariantList m_items;
};

#endif // SELAHSTATUS_H
