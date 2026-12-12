/*
  Q Light Controller Plus
  CustomPopupDialog.qml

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

Dialog
{
    id: control
    anchors.centerIn: parent
    width: mainView.width / 3
    parent: mainView

    modal: true
    closePolicy: Popup.CloseOnEscape
    title: ""
    standardButtons: Dialog.Ok | Dialog.Cancel
    // Selah: console widgets are created outside the scope of the main view
    onVisibleChanged: if (typeof mainView !== "undefined" && mainView) mainView.setDimScreen(visible)

    property string message: ""

    signal clicked(int role)

    function setButtonStatus(index, status)
    {
        buttonBoxControl.itemAt(index).enabled = status
    }

    header:
        Label
        {
            text: control.title
            color: UISettings.fgMain
            visible: control.title
            elide: Label.ElideRight
            font.family: UISettings.robotoFontName
            font.pixelSize: UISettings.textSizeDefault
            font.bold: true
            padding: 14
            background:
                Item
                {
                    Rectangle
                    {
                        x: 1
                        y: parent.height - 1
                        width: parent.width - 2
                        height: 1
                        color: UISettings.borderSoft
                    }
                }
        }

    background:
        Rectangle
        {
            color: UISettings.bgMedium
            radius: UISettings.radiusLarge
            border.color: UISettings.bgLight
            border.width: 1

            focus: true
            Keys.onPressed: (event) =>
            {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                {
                    control.accept()
                    event.accepted = true
                }
            }
        }

    contentItem:
        Text
        {
            visible: message
            anchors.centerIn: parent
            font.family: UISettings.robotoFontName
            font.pixelSize: UISettings.textSizeDefault
            color: UISettings.fgMain
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.Wrap
            text: message
        }

    footer:
        DialogButtonBox
        {
            id: buttonBoxControl
            visible: count > 0

            // Selah: keys a finger can hit
            contentItem.implicitHeight: UISettings.iconSizeDefault * 1.5
            padding: UISettings.iconSizeDefault * 0.25
            spacing: UISettings.iconSizeDefault * 0.25

            onClicked: function(button)
            {
                var role = button.DialogButtonBox.buttonRole
                if (role === DialogButtonBox.YesRole)
                    control.clicked(Dialog.Yes)
                else if (role === DialogButtonBox.NoRole)
                    control.clicked(Dialog.No)
                else if (role === DialogButtonBox.AcceptRole)
                    control.clicked(Dialog.Ok)
                else if (role === DialogButtonBox.ApplyRole)
                    control.clicked(Dialog.Apply)
                else if (role === DialogButtonBox.RejectRole)
                    control.clicked(Dialog.Cancel)
            }

            background:
                Rectangle
                {
                    implicitHeight: UISettings.iconSizeDefault * 1.5
                    color: "transparent"
                }

            delegate:
                Button
                {
                    id: buttonControl
                    implicitWidth: UISettings.bigItemHeight * 2.4
                    implicitHeight: UISettings.iconSizeDefault * 1.5

                    hoverEnabled: true

                    contentItem:
                        Text
                        {
                            text: buttonControl.text
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 1.2
                            font.bold: true
                            opacity: enabled ? 1.0 : 0.3
                            color: UISettings.fgMain
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }

                    background:
                        Rectangle
                        {
                            property bool primary: buttonControl.DialogButtonBox.buttonRole === DialogButtonBox.AcceptRole
                                                   || buttonControl.DialogButtonBox.buttonRole === DialogButtonBox.YesRole
                                                   || buttonControl.DialogButtonBox.buttonRole === DialogButtonBox.ApplyRole
                            color: buttonControl.down ? UISettings.highlightPressed
                                   : primary ? (buttonControl.hovered ? Qt.lighter(UISettings.highlight, 1.12) : UISettings.highlight)
                                             : (buttonControl.hovered ? UISettings.bgHover : UISettings.bgControl)
                            opacity: enabled ? 1 : 0.3
                            radius: UISettings.radius
                            border.color: primary ? UISettings.highlight : UISettings.borderSoft
                            border.width: 1
                        }
                }
        }
}
