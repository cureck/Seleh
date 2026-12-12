/*
  Q Light Controller Plus
  PopupPINRequest.qml

  Copyright (c) Massimo Callegari

  Modified for Selah (2026): a number pad instead of a text field.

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

import org.qlcplus.classes 1.0
import "."

CustomPopupDialog
{
    id: pinRequestDialog
    // Selah: wide enough for the number pad
    width: Math.max(mainView.width / 3, pinPad.implicitWidth + UISettings.iconSizeDefault * 2)

    property string currentPIN: ""
    property alias sessionValidate: validateCheck.checked
    property alias pinField: pinPad

    onOpened:
    {
        // Selah: forget the PIN typed last time, or OK on an empty pad
        // would send the earlier (right) PIN again
        currentPIN = ""
        pinPad.clear()
        pinPad.forceActiveFocus()
    }

    contentItem:
        ColumnLayout
        {
            spacing: UISettings.iconSizeDefault * 0.3

            RobotoText
            {
                Layout.alignment: Qt.AlignHCenter
                label: qsTr("Page PIN")
            }

            // Selah: a number pad for a console without a keyboard (a keyboard still works)
            SelahKeypad
            {
                id: pinPad
                Layout.alignment: Qt.AlignHCenter
                onValueChanged: pinRequestDialog.currentPIN = value
                onCompleted: pinRequestDialog.accept()
            }

            Row
            {
                Layout.alignment: Qt.AlignHCenter
                spacing: 5

                CustomCheckBox
                {
                    id: validateCheck
                }

                RobotoText
                {
                    label: qsTr("Remember for this session")
                }
            }
        }
}
