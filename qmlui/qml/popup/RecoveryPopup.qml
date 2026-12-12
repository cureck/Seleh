/*
  Selah
  RecoveryPopup.qml

  Modified for Selah (2026): new file.

  Selah did not close properly last time and a copy of the show was kept:
  use that copy, or stay with the show as it was saved.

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

Popup
{
    id: recoveryPopup
    objectName: "recoveryPopup"
    parent: mainView
    anchors.centerIn: parent
    width: Math.min(mainView.width * 0.62, UISettings.bigItemHeight * 10)
    height: Math.min(mainView.height * 0.6, UISettings.bigItemHeight * 5)
    modal: true
    closePolicy: Popup.NoAutoClose
    padding: UISettings.iconSizeDefault * 0.6

    onVisibleChanged: if (typeof mainView !== "undefined" && mainView) mainView.setDimScreen(visible)

    background:
        Rectangle
        {
            color: UISettings.bgMedium
            radius: UISettings.radiusLarge
            border.color: UISettings.bgLight
            border.width: 1
        }

    contentItem:
        ColumnLayout
        {
            spacing: UISettings.iconSizeDefault * 0.4

            Text
            {
                Layout.fillWidth: true
                text: qsTr("Selah did not close properly last time")
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 2
                font.bold: true
                color: UISettings.fgMain
                wrapMode: Text.Wrap
            }

            Text
            {
                objectName: "recoveryText"
                Layout.fillWidth: true
                Layout.fillHeight: true
                text: qsTr("A copy of the show from %1 was kept. It holds changes that had not been saved yet.\n\n" +
                           "Use that copy, or keep the show as it was last saved. Either way both stay in the folder \"Selah copies\" next to the show.")
                          .arg(safetyNet.recoveredTime)
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 1.25
                color: UISettings.fgLight
                wrapMode: Text.Wrap
                verticalAlignment: Text.AlignTop
            }

            RowLayout
            {
                Layout.fillWidth: true
                spacing: UISettings.iconSizeDefault * 0.4

                SelahKey
                {
                    objectName: "recoveryKeep"
                    label: qsTr("Keep the saved show")
                    onClicked:
                    {
                        safetyNet.dismissRecovered()
                        recoveryPopup.close()
                    }
                }
                SelahKey
                {
                    objectName: "recoveryUse"
                    primary: true
                    label: qsTr("Use the kept copy")
                    onClicked:
                    {
                        recoveryPopup.close()
                        safetyNet.useRecovered()
                    }
                }
            }
        }
}
