/*
  Selah
  SelahKey.qml

  Modified for Selah (2026): new file.

  One large key for a finger. The whole face takes the touch.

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

Rectangle
{
    id: key
    property string label: ""
    /** The key that carries the main action of a screen */
    property bool primary: false
    property real textScale: 1.5
    signal clicked()

    Layout.fillWidth: true
    implicitHeight: UISettings.iconSizeDefault * 1.7
    Layout.preferredHeight: implicitHeight
    radius: UISettings.radiusLarge
    opacity: enabled ? 1.0 : 0.45
    color: keyArea.pressed ? UISettings.highlightPressed
                           : (primary ? UISettings.accent : UISettings.bgControl)
    border.width: 1
    border.color: primary ? UISettings.accent : UISettings.bgLight

    Text
    {
        anchors.fill: parent
        anchors.margins: 6
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: key.label
        font.family: UISettings.robotoFontName
        font.pixelSize: UISettings.textSizeDefault * key.textScale
        font.bold: true
        wrapMode: Text.Wrap
        color: key.primary && !keyArea.pressed ? UISettings.fgOnAccent : UISettings.fgMain
    }

    MouseArea
    {
        id: keyArea
        anchors.fill: parent
        onClicked: key.clicked()
    }
}
