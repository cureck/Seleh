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
import QtQuick.Controls
import QtQuick.Controls.Basic

import org.qlcplus.classes 1.0
import "."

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

    /* Selah: a note behind a key. The label is drawn as a key, and its text opens when the key is touched */
    property string keyText: labelObj ? labelObj.keyText : ""
    property bool noteUi: false

    Rectangle
    {
        visible: labelRoot.keyText !== ""
        anchors.fill: parent
        radius: UISettings.radius * 1.5
        color: noteKeyArea.pressed ? UISettings.highlightPressed : UISettings.bgControl
        border.width: 1
        border.color: UISettings.bgLight

        Text
        {
            anchors.centerIn: parent
            property string label: labelRoot.keyText
            text: label
            // the text behind the key may be set small; the key itself is for a finger
            font.family: labelObj ? labelObj.font.family : UISettings.robotoFontName
            font.pixelSize: Math.max(labelObj ? labelObj.font.pixelSize : 0, UISettings.textSizeDefault * 1.2)
            font.bold: true
            color: UISettings.fgMain
        }

        MouseArea
        {
            id: noteKeyArea
            anchors.fill: parent
            enabled: !virtualConsole.editMode
            onClicked:
            {
                labelRoot.noteUi = true
                notePopup.item.open()
            }
        }
    }

    Loader
    {
        id: notePopup
        active: labelRoot.noteUi
        sourceComponent:
            CustomPopupDialog
            {
                parent: Overlay.overlay
                width: Math.min(UISettings.bigItemHeight * 9, parent ? parent.width * 0.7 : 800)
                title: labelRoot.keyText
                standardButtons: Dialog.Ok

                contentItem:
                    Text
                    {
                        objectName: "noteText"
                        padding: UISettings.iconSizeDefault * 0.4
                        text: labelObj ? labelObj.caption : ""
                        // a caption with markup is shown as written; plain text keeps its line breaks
                        textFormat: text.indexOf("<") >= 0 ? Text.StyledText : Text.PlainText
                        font.family: UISettings.robotoFontName
                        font.pixelSize: UISettings.textSizeDefault * 1.2
                        lineHeight: 1.2
                        wrapMode: Text.Wrap
                        color: UISettings.fgMain
                    }
            }
    }

    Text
    {
        visible: labelRoot.keyText === ""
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
