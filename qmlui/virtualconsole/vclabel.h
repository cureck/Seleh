/*
  Q Light Controller Plus
  vclabel.h

  Copyright (c) Massimo Callegari

  Modified for Selah (2026): a note can sit behind a key (KeyText).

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

#ifndef VCLABEL_H
#define VCLABEL_H

#include "vcwidget.h"

#define KXMLQLCVCLabel QStringLiteral("Label")

class VCLabel : public VCWidget
{
    Q_OBJECT

    Q_PROPERTY(QString keyText READ keyText WRITE setKeyText NOTIFY keyTextChanged)

    /*********************************************************************
     * Initialization
     *********************************************************************/

public:
    explicit VCLabel(Doc* doc = nullptr, QObject *parent = nullptr);
    virtual ~VCLabel();

    /** @reimp */
    QString defaultCaption() const override;

    /** @reimp */
    void setupLookAndFeel(qreal pixelDensity, int page) override;

    /** @reimp */
    void render(QQuickView *view, QQuickItem *parent) override;

    /** @reimp */
    VCWidget *createCopy(VCWidget *parent) const override;

    /*********************************************************************
     * Load & Save
     *********************************************************************/
public:
    /** @reimp */
    bool loadXML(QXmlStreamReader &root) override;

    /** @reimp */
    bool saveXML(QXmlStreamWriter *doc) const override;

    /*********************************************************************
     * Selah: a note behind a key
     *********************************************************************/
public:
    /** When set, the label is drawn as a key with this text, and its caption
     *  (a note, such as a help text) opens when the key is touched */
    QString keyText() const;
    void setKeyText(QString text);

signals:
    void keyTextChanged();

private:
    QString m_keyText;
};

#endif
