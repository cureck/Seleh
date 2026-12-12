/*
  Selah
  TakeOverTray.qml

  Modified for Selah (2026): new file.

  The tray at the bottom of every console page: what has been taken over from
  the cue (faders, pads, latched keys), Undo for the last touch, and one key
  that gives everything back. After a look is saved it says so for a few
  seconds, with an Undo.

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
    id: tray
    objectName: "takeOverTray"
    height: UISettings.iconSizeDefault * 1.5
    color: active ? "#3A2A18" : UISettings.bgStrong

    /** Something is taken over (masters held low do not count) */
    readonly property int releasable:
    {
        var n = 0
        var list = safetyNet.takeOvers
        for (var i = 0; i < list.length; i++)
            if (!list[i].held) n++
        return n
    }
    readonly property bool active: releasable > 0
    property string noticeText: ""

    Rectangle
    {
        width: parent.width
        height: 1
        color: tray.active ? UISettings.accent : UISettings.borderSoft
    }

    Connections
    {
        target: safetyNet
        function onNotice(text)
        {
            tray.noticeText = text
            noticeTimer.restart()
        }
    }

    Timer
    {
        id: noticeTimer
        interval: 12000
        onTriggered: tray.noticeText = ""
    }

    RowLayout
    {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        spacing: 10

        Text
        {
            objectName: "trayHeading"
            text: tray.active ? (tray.releasable > 1 ? qsTr("Taken over from the cue (%1)").arg(tray.releasable)
                                                     : qsTr("Taken over from the cue"))
                              : qsTr("Nothing is taken over from the cue")
            font.family: UISettings.robotoFontName
            font.pixelSize: UISettings.textSizeDefault * 0.9
            font.bold: tray.active
            color: tray.active ? UISettings.accent : UISettings.fgMedium
        }

        /* one chip per take-over; a touch on a chip gives that one back */
        ListView
        {
            id: chipList
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: ListView.Horizontal
            clip: true
            spacing: 6
            boundsBehavior: Flickable.StopAtBounds
            model: safetyNet.takeOvers

            delegate:
                Item
                {
                    height: chipList.height
                    width: chip.width

                    Rectangle
                    {
                        id: chip
                        anchors.verticalCenter: parent.verticalCenter
                        height: parent.height * 0.66
                        width: chipText.implicitWidth + height * (modelData.held ? 0.7 : 1.3)
                        radius: height / 2
                        color: chipArea.pressed ? UISettings.highlightPressed : UISettings.bgControl
                        border.width: 1
                        border.color: modelData.held ? UISettings.borderSoft : UISettings.accent

                        Text
                        {
                            id: chipText
                            x: parent.height * 0.35
                            anchors.verticalCenter: parent.verticalCenter
                            property string label: modelData.label
                            text: label
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 0.9
                            color: modelData.held ? UISettings.fgMedium : UISettings.fgMain
                        }

                        /* the mark that says "a touch here gives it back" */
                        Text
                        {
                            visible: !modelData.held
                            anchors.right: parent.right
                            anchors.rightMargin: parent.height * 0.3
                            anchors.verticalCenter: parent.verticalCenter
                            text: "×"
                            font.pixelSize: UISettings.textSizeDefault
                            color: UISettings.accent
                        }

                        MouseArea
                        {
                            id: chipArea
                            anchors.fill: parent
                            enabled: !modelData.held
                            onClicked: modelData.external ? safetyNet.releaseExternal(modelData.id) : safetyNet.release(modelData.id)
                        }
                    }
                }
        }

        /* more chips than fit: the list slides sideways, and this says so */
        Text
        {
            visible: chipList.contentWidth > chipList.width + 2 && !chipList.atXEnd
            text: qsTr("more \u203A")
            font.family: UISettings.robotoFontName
            font.pixelSize: UISettings.textSizeDefault * 0.9
            font.bold: true
            color: UISettings.accent
        }

        SelahKey
        {
            objectName: "trayUndo"
            Layout.fillWidth: false
            Layout.preferredWidth: Math.max(UISettings.bigItemHeight * 1.6, undoText.implicitWidth + 30)
            Layout.preferredHeight: tray.height * 0.74
            implicitHeight: tray.height * 0.74
            textScale: 0.95
            enabled: safetyNet.canUndo
            label: safetyNet.canUndo && safetyNet.undoLabel !== "" ? qsTr("Undo: %1").arg(safetyNet.undoLabel) : qsTr("Undo")
            onClicked: safetyNet.undo()

            Text
            {
                id: undoText
                visible: false
                text: parent.label
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 0.95
                font.bold: true
            }
        }

        SelahKey
        {
            objectName: "trayReleaseAll"
            Layout.fillWidth: false
            Layout.preferredWidth: UISettings.bigItemHeight * 1.9
            Layout.preferredHeight: tray.height * 0.74
            implicitHeight: tray.height * 0.74
            textScale: 0.95
            enabled: tray.active
            primary: tray.active
            label: qsTr("Release all")
            onClicked: safetyNet.releaseAll()
        }
    }

    /* "Saved", with an Undo, for a few seconds after a look went into the show file;
       or a line about something that could not be done */
    Rectangle
    {
        id: banner
        objectName: "savedBanner"
        visible: safetyNet.savedLabel !== "" || tray.noticeText !== ""
        anchors.bottom: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 8
        width: Math.min(parent.width - 40, bannerRow.implicitWidth + 40)
        height: UISettings.iconSizeDefault * 1.6
        radius: UISettings.radiusLarge
        color: UISettings.bgMedium
        border.width: 2
        border.color: UISettings.accent
        z: 20

        readonly property bool isSaved: safetyNet.savedLabel !== ""

        RowLayout
        {
            id: bannerRow
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 12
            spacing: 16

            Column
            {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                spacing: 1

                Text
                {
                    objectName: "savedBannerText"
                    width: parent.width
                    text: banner.isSaved ? safetyNet.savedLabel : tray.noticeText
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.15
                    font.bold: true
                    color: UISettings.fgMain
                    elide: Text.ElideRight
                    wrapMode: banner.isSaved ? Text.NoWrap : Text.Wrap
                    maximumLineCount: 2
                }
                Text
                {
                    visible: banner.isSaved
                    width: parent.width
                    text: safetyNet.savedNote
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 0.85
                    color: UISettings.fgMedium
                    elide: Text.ElideRight
                }
            }

            SelahKey
            {
                objectName: "savedUndo"
                visible: banner.isSaved
                Layout.fillWidth: false
                Layout.preferredWidth: UISettings.bigItemHeight * 1.4
                Layout.preferredHeight: banner.height * 0.72
                implicitHeight: banner.height * 0.72
                textScale: 1.1
                primary: true
                label: qsTr("Undo")
                onClicked: safetyNet.undoSave()
            }
        }
    }
}
