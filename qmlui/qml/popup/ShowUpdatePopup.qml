/*
  Selah
  ShowUpdatePopup.qml

  Modified for Selah (2026): new file.

  Says that an update for the show is waiting, and applies it when asked.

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
    id: updatePopup
    objectName: "showUpdatePopup"
    parent: mainView
    anchors.centerIn: parent
    width: Math.min(mainView.width * 0.66, UISettings.bigItemHeight * 11)
    height: Math.min(mainView.height * 0.74, UISettings.bigItemHeight * 6.5)
    modal: true
    closePolicy: Popup.NoAutoClose
    padding: UISettings.iconSizeDefault * 0.6

    /* "offer" the updates, "working" while the show reopens, then the "result" */
    property string stage: "offer"

    onAboutToShow: stage = "offer"
    onVisibleChanged: if (typeof mainView !== "undefined" && mainView) mainView.setDimScreen(visible)

    Connections
    {
        target: showUpdates
        function onLastResultChanged()
        {
            if (updatePopup.stage === "working")
                updatePopup.stage = "result"
        }
    }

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
                text: updatePopup.stage === "result"
                      ? (showUpdates.lastFailed ? qsTr("The update was not applied") : qsTr("The show is up to date"))
                      : (showUpdates.pendingCount === 1 ? qsTr("An update for this show is ready")
                                                        : qsTr("%1 updates for this show are ready").arg(showUpdates.pendingCount))
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 2
                font.bold: true
                color: UISettings.fgMain
                wrapMode: Text.Wrap
            }

            /* What is waiting */
            ListView
            {
                id: updateList
                visible: updatePopup.stage !== "result"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: UISettings.iconSizeDefault * 0.25
                model: showUpdates.pending
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: updateList.contentHeight > updateList.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }

                delegate:
                    Column
                    {
                        width: updateList.width
                        spacing: 2

                        Text
                        {
                            width: parent.width
                            text: modelData.title
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 1.3
                            font.bold: true
                            color: UISettings.accent
                            wrapMode: Text.Wrap
                        }
                        Text
                        {
                            width: parent.width
                            visible: text !== ""
                            text: modelData.notes
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 1.15
                            color: UISettings.fgLight
                            wrapMode: Text.Wrap
                        }
                    }
            }

            Text
            {
                visible: updatePopup.stage !== "result"
                Layout.fillWidth: true
                text: updatePopup.stage === "working"
                      ? qsTr("Working: the show is being changed and opened again.")
                      : qsTr("Selah first keeps a copy of the show as it is now, then makes the change and opens the show again. " +
                             "The lights blink while it reopens, so do not apply an update during a service.")
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 1.1
                color: UISettings.fgMedium
                wrapMode: Text.Wrap
            }

            /* What happened */
            Flickable
            {
                id: resultFlick
                visible: updatePopup.stage === "result"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentHeight: resultText.implicitHeight
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: resultFlick.contentHeight > resultFlick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }

                Text
                {
                    id: resultText
                    objectName: "showUpdateResult"
                    width: resultFlick.width
                    text: showUpdates.lastResult
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.25
                    color: UISettings.fgLight
                    wrapMode: Text.Wrap
                }
            }

            RowLayout
            {
                Layout.fillWidth: true
                spacing: UISettings.iconSizeDefault * 0.4

                SelahKey
                {
                    objectName: "showUpdateLater"
                    visible: updatePopup.stage === "offer"
                    label: qsTr("Not now")
                    onClicked: updatePopup.close()
                }
                SelahKey
                {
                    objectName: "showUpdateApply"
                    visible: updatePopup.stage === "offer"
                    primary: true
                    label: showUpdates.pendingCount === 1 ? qsTr("Apply the update") : qsTr("Apply the updates")
                    onClicked:
                    {
                        updatePopup.stage = "working"
                        showUpdates.applyAll()
                    }
                }
                SelahKey
                {
                    objectName: "showUpdateClose"
                    visible: updatePopup.stage === "result"
                    primary: true
                    label: qsTr("Close")
                    onClicked: updatePopup.close()
                }
            }
        }
}
