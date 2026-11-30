/*
  Q Light Controller Plus
  MenuBarEntry.qml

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
import QtQuick.Layouts
import QtQuick.Controls.Basic

import "."

Button
{
    id: control
    //implicitWidth: contentItem.width + 10
    implicitHeight: parent.height

    hoverEnabled: true
    checkable: true
    padding: 0
    topPadding: 0
    bottomPadding: 0
    leftPadding: UISettings.radius * 1.5
    rightPadding: UISettings.radius * 2

    property string imgSource: ""
    property string faSource: ""
    property color faColor: UISettings.fgLight
    property string entryText: ""
    property real mFontSize: UISettings.textSizeDefault * 0.70
    property int iconSize: imgSource ? Math.round((height - topPadding - bottomPadding) * 0.62) : 0
    property int iconRotation: 0

    property Gradient bgGradient: defBgGradient
    property Gradient selGradient: defSelectionGradient
    property Gradient pressedGradient: defPressedGradient
    property color checkedColor: UISettings.toolbarSelectionMain

    signal rightClicked

    Gradient
    {
        id: defBgGradient
        GradientStop { position: 0; color: "transparent" }
    }
    Gradient
    {
        id: defSelectionGradient
        GradientStop { position: 0; color: UISettings.toolbarHoverStart }
        GradientStop { position: 1; color: UISettings.toolbarHoverEnd }
    }
    Gradient
    {
        id: defPressedGradient
        GradientStop { position: 0; color: UISettings.bgHover }
        GradientStop { position: 1; color: UISettings.bgHover }
    }

    contentItem:
        Row
        {
            id: entryContents
            width: (btnIcon.visible ? btnIcon.width + spacing : 0) + (faIcon.visible ? faIcon.width + spacing : 0) + btnLabel.width
            spacing: UISettings.radius * 1.5

            Image
            {
                id: btnIcon
                visible: control.imgSource
                anchors.verticalCenter: parent.verticalCenter
                height: control.iconSize
                width: control.iconSize
                rotation: iconRotation
                source: control.imgSource
                sourceSize: Qt.size(control.iconSize, control.iconSize)
            }

            Text
            {
                id: faIcon
                visible: faSource ? true : false
                anchors.verticalCenter: parent.verticalCenter
                color: faColor
                font.family: UISettings.fontAwesomeFontName
                font.pixelSize: control.height * 0.55
                text: faSource
            }

            RobotoText
            {
                id: btnLabel
                height: control.height
                label: control.entryText
                fontSize: control.mFontSize
                fontBold: true
                labelColor: (control.checkable && !control.checked && !control.hovered) ? UISettings.fgLight : UISettings.fgMain

                Rectangle
                {
                    id: selRect
                    y: parent.height - height - 1
                    height: Math.max(2, UISettings.listItemHeight * 0.09)
                    width: parent.width
                    radius: height / 2
                    color: checked ? checkedColor : "transparent"

                }
            }
        }

    background:
        Item
        {
            opacity: enabled ? 1 : 0.3

            Rectangle
            {
                anchors.fill: parent
                anchors.topMargin: UISettings.radius * 0.75
                anchors.bottomMargin: UISettings.radius * 0.75
                radius: UISettings.radius
                gradient: pressed ? pressedGradient : (hovered ? selGradient : bgGradient)
            }
        }


    MouseArea
    {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton

        onClicked: (mouse) =>
        {
            if (mouse.button === Qt.RightButton)
                control.rightClicked()
        }
    }
}

