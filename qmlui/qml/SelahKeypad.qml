/*
  Selah
  SelahKeypad.qml

  Modified for Selah (2026): new file.

  A number pad for a finger: for a PIN on a console that has no keyboard.
  A keyboard, where there is one, works too.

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
import QtQuick.Layouts

import "."

FocusScope
{
    id: pad
    implicitWidth: keySize * 3 + grid.columnSpacing * 2
    implicitHeight: dots.height + noteText.height + keySize * 4 + grid.rowSpacing * 4

    property string value: ""
    property int maxLength: 4
    property real keySize: UISettings.iconSizeDefault * 1.9
    /** Shown under the dots: "Wrong PIN" and the like */
    property string note: ""

    /** All digits are in */
    signal completed(string value)

    function clear()
    {
        value = ""
    }

    function press(digit)
    {
        if (value.length >= maxLength)
            return
        note = ""
        value += digit
        if (value.length === maxLength)
            completed(value)
    }

    function back()
    {
        value = value.substring(0, value.length - 1)
    }

    focus: true
    Keys.onPressed: (event) =>
    {
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9)
        {
            press(String(event.key - Qt.Key_0))
            event.accepted = true
        }
        else if (event.key === Qt.Key_Backspace)
        {
            back()
            event.accepted = true
        }
    }

    /* one dot per digit: the PIN itself is not shown */
    Row
    {
        id: dots
        anchors.horizontalCenter: parent.horizontalCenter
        height: UISettings.iconSizeDefault
        spacing: UISettings.iconSizeDefault * 0.35

        Repeater
        {
            model: pad.maxLength
            Rectangle
            {
                anchors.verticalCenter: parent.verticalCenter
                width: UISettings.iconSizeDefault * 0.45
                height: width
                radius: width / 2
                color: index < pad.value.length ? UISettings.accent : "transparent"
                border.width: 2
                border.color: index < pad.value.length ? UISettings.accent : UISettings.bgLighter
            }
        }
    }

    Text
    {
        id: noteText
        objectName: "keypadNote"
        anchors.top: dots.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        height: UISettings.textSizeDefault * 1.6
        text: pad.note
        font.family: UISettings.robotoFontName
        font.pixelSize: UISettings.textSizeDefault
        font.bold: true
        color: UISettings.accent
        verticalAlignment: Text.AlignVCenter
    }

    GridLayout
    {
        id: grid
        anchors.top: noteText.bottom
        anchors.topMargin: rowSpacing
        anchors.horizontalCenter: parent.horizontalCenter
        columns: 3
        columnSpacing: UISettings.iconSizeDefault * 0.25
        rowSpacing: UISettings.iconSizeDefault * 0.25

        Repeater
        {
            model: ["1", "2", "3", "4", "5", "6", "7", "8", "9", "", "0", "⌫"]
            SelahKey
            {
                objectName: modelData === "⌫" ? "keypadBack" : "keypad" + modelData
                Layout.fillWidth: false
                Layout.preferredWidth: pad.keySize
                Layout.preferredHeight: pad.keySize
                implicitHeight: pad.keySize
                opacity: modelData === "" ? 0 : 1
                enabled: modelData !== ""
                label: modelData
                textScale: 2.0
                onClicked:
                {
                    if (modelData === "⌫")
                        pad.back()
                    else
                        pad.press(modelData)
                }
            }
        }
    }
}
