/*
  Selah
  BuildNoticePopup.qml

  Modified for Selah (2026): new file.

  Says that a newer build of Selah is out. It opens the download page when
  asked; nothing is installed from here.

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
    id: noticePopup
    objectName: "buildNoticePopup"
    parent: mainView
    anchors.centerIn: parent
    width: Math.min(mainView.width * 0.66, UISettings.bigItemHeight * 11)
    height: Math.min(mainView.height * 0.74, UISettings.bigItemHeight * 6.5)
    modal: true
    closePolicy: Popup.CloseOnEscape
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
                text: qsTr("A newer build of Selah is ready")
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 2
                font.bold: true
                color: UISettings.fgMain
                wrapMode: Text.Wrap
            }

            Text
            {
                objectName: "buildNoticeTitle"
                Layout.fillWidth: true
                text: buildNotice.title
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 1.3
                font.bold: true
                color: UISettings.accent
                wrapMode: Text.Wrap
            }

            Flickable
            {
                id: notesFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentHeight: notesText.implicitHeight
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: notesFlick.contentHeight > notesFlick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }

                Text
                {
                    id: notesText
                    width: notesFlick.width
                    text: buildNotice.notes
                    textFormat: Text.PlainText
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.1
                    color: UISettings.fgLight
                    wrapMode: Text.Wrap
                }
            }

            Text
            {
                Layout.fillWidth: true
                text: qsTr("Selah does not update itself. Download the build, then install it when no service is near: " +
                           "never on the day of a service. This copy (%1) keeps working until you replace it.").arg(buildNotice.thisBuild)
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 1.1
                color: UISettings.fgMedium
                wrapMode: Text.Wrap
            }

            RowLayout
            {
                Layout.fillWidth: true
                spacing: UISettings.iconSizeDefault * 0.4

                SelahKey
                {
                    objectName: "buildNoticeSkip"
                    label: qsTr("Skip this build")
                    onClicked:
                    {
                        buildNotice.skipThisBuild()
                        noticePopup.close()
                    }
                }
                SelahKey
                {
                    objectName: "buildNoticeLater"
                    label: qsTr("Later")
                    onClicked: noticePopup.close()
                }
                SelahKey
                {
                    objectName: "buildNoticeOpen"
                    primary: true
                    label: qsTr("Open the download page")
                    onClicked:
                    {
                        buildNotice.openDownload()
                        noticePopup.close()
                    }
                }
            }
        }
}
