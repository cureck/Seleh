/*
  Q Light Controller Plus
  CustomCheckBox.qml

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
import QtQuick.Controls.Basic

import "."

RadioButton
{
    id: controlRoot
    implicitWidth: UISettings.iconSizeDefault
    implicitHeight: UISettings.iconSizeDefault
    hoverEnabled: true
    autoExclusive: false
    focusPolicy: Qt.StrongFocus

    property color bgColor: UISettings.bgControl
    property color hoverColor: UISettings.bgHover
    property color pressColor: UISettings.highlightPressed
    property string tooltip: ""

    Rectangle
    {
        anchors.fill: parent
        z: 3
        color: "black"
        opacity: 0.4
        visible: !controlRoot.enabled
    }

    ToolTip
    {
        visible: tooltip && hovered
        text: tooltip
        delay: 1000
        timeout: 5000
        background:
            Rectangle
            {
                color: UISettings.bgStronger
                radius: UISettings.radius
                border.width: 1
                border.color: UISettings.borderSoft
            }
        contentItem:
            Text
            {
              text: tooltip
              color: UISettings.fgMain
              font.family: UISettings.robotoFontName
              font.pixelSize: UISettings.textSizeDefault * 0.75
          }
    }

    background:
        Rectangle
        {
            id: cbBody
            color: controlRoot.checked ? UISettings.highlight : (hovered ? hoverColor : bgColor)
            radius: UISettings.radius
            border.color: controlRoot.checked ? UISettings.highlight : (controlRoot.activeFocus ? UISettings.highlight : UISettings.bgLighter)
            border.width: 1
        }

    indicator:
        Text
        {
            visible: checked
            anchors.centerIn: parent
            color: "white"
            font.family: UISettings.fontAwesomeFontName
            font.pixelSize: controlRoot.height * 0.58
            text: FontAwesome.fa_check
        }
}
