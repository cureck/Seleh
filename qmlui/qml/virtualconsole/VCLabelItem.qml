/*
  Q Light Controller Plus
  VCLabelItem.qml

  Copyright (c) Massimo Callegari

  Modified for Selah (2026): restyled.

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

import QtQuick

import org.qlcplus.classes 1.0

VCWidgetItem
{
    id: labelRoot
    property VCLabel labelObj: null
    clip: true
    defaultSurface: "transparent"

    onLabelObjChanged:
    {
        setCommonProperties(labelObj)
    }

    /* Selah: a caption with line breaks (<br>) is a note, such as a list of
       steps. It is set from the top left and may use <b> and <font color>. */
    property bool isNote: labelObj ? labelObj.caption.indexOf("<br>") >= 0 : false

    Text
    {
        x: 2
        width: parent.width - 4
        height: parent.height
        font: labelObj ? labelObj.font : Qt.font({ family: UISettings.robotoFontName })
        text: labelObj ? labelObj.caption : ""
        textFormat: labelRoot.isNote ? Text.StyledText : Text.AutoText
        verticalAlignment: labelRoot.isNote ? Text.AlignTop : Text.AlignVCenter
        horizontalAlignment: labelRoot.isNote ? Text.AlignLeft : Text.AlignHCenter
        wrapMode: Text.Wrap
        lineHeight: labelRoot.isNote ? 1.15 : 0.95
        color: labelRoot.textColor
    }
}
