/*
  Q Light Controller Plus
  VCCueListItem.qml

  Copyright (c) Massimo Callegari

  Modified for Selah (2026): restyled; a tap on a cue arms it as the next
  one for GO; optional record keys.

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
import QtQuick.Controls
import QtQuick.Controls.Basic

import org.qlcplus.classes 1.0
import "."

VCWidgetItem
{
    id: cueListRoot
    property VCCueList cueListObj: null
    property int contentWidth: width - (sideFaderLayout.visible ? sideFaderLayout.width : 0)
    property int buttonsLayout: cueListObj ? cueListObj.playbackLayout : VCCueList.PlayPauseStop
    property int playbackStatus: cueListObj ? cueListObj.playbackStatus : VCCueList.Stopped
    property int sideFaderMode: cueListObj ? cueListObj.sideFaderMode : VCCueList.None

    property int progressStatus: VCCueList.ProgressIdle
    property real progressValue: 0

    // the transport grows with the widget, so it can be sized for fingers
    property real transportHeight: Math.max(UISettings.iconSizeMedium, Math.min(height * 0.15, UISettings.iconSizeDefault * 2.1))
    property string progressText: ""

    /* Selah: record keys (Update cue, New cue, Clear) */
    property bool recordKeys: cueListObj ? cueListObj.recordEnabled : false
    property real recordHeight: Math.max(UISettings.iconSizeMedium, transportHeight * 0.8)
    property string recordNote: ""

    function showRecordNote(text)
    {
        recordNote = text
        recordNoteTimer.restart()
    }

    function recordBlocked()
    {
        var reason = cueListObj.recordBlockReason()
        if (reason === "")
            return false

        recordPopups.item.info.message = reason
        recordPopups.item.info.open()
        return true
    }

    Timer
    {
        id: recordNoteTimer
        interval: 3000
        onTriggered: cueListRoot.recordNote = ""
    }

    Loader
    {
        id: recordPopups
        active: cueListRoot.recordKeys
        sourceComponent:
            Item
            {
                property alias info: infoPopup
                property alias update: updatePopup
                property alias add: addPopup

                CustomPopupDialog
                {
                    id: infoPopup
                    parent: Overlay.overlay
                    width: UISettings.bigItemHeight * 6
                    title: qsTr("Not saved")
                    standardButtons: Dialog.Ok
                }

                CustomPopupDialog
                {
                    id: updatePopup
                    parent: Overlay.overlay
                    width: UISettings.bigItemHeight * 6
                    title: qsTr("Update cue")
                    standardButtons: Dialog.Ok | Dialog.Cancel

                    property int cueIndex: -1

                    onAccepted:
                    {
                        if (cueListObj.playbackIndex !== cueIndex)
                            return
                        if (cueListObj.updateRunningStep())
                            cueListRoot.showRecordNote(qsTr("Cue %1 updated. Save the project to keep it.").arg(cueIndex + 1))
                    }
                }

                CustomPopupDialog
                {
                    id: addPopup
                    parent: Overlay.overlay
                    width: UISettings.bigItemHeight * 6
                    title: qsTr("New cue")
                    standardButtons: Dialog.Ok | Dialog.Cancel

                    property string place: ""

                    function ask(name, where)
                    {
                        place = where
                        nameBox.text = name
                        open()
                        nameBox.selectAndFocus()
                    }

                    onAccepted:
                    {
                        var idx = cueListObj.addStepFromOutput(nameBox.text)
                        if (idx < 0)
                            return
                        chWidget.scrollToItem(idx)
                        cueListRoot.showRecordNote(qsTr("Cue %1 added. Save the project to keep it.").arg(idx + 1))
                    }

                    contentItem:
                        ColumnLayout
                        {
                            spacing: UISettings.radius * 2

                            RobotoText
                            {
                                Layout.fillWidth: true
                                height: UISettings.listItemHeight
                                label: addPopup.place
                            }
                            CustomTextEdit
                            {
                                id: nameBox
                                Layout.fillWidth: true
                                height: UISettings.listItemHeight * 1.3
                                onAccepted: addPopup.accept()
                            }
                        }
                }
            }
    }
    clip: true
    defaultSurface: UISettings.bgStrong

    onCueListObjChanged:
    {
        setCommonProperties(cueListObj)
    }

    /* Selah: the transport keys stay neutral and only their glyphs take a colour,
       so the GO key is the one coloured key of the widget */
    property bool isStopped: playbackStatus === VCCueList.Stopped
    property bool isPaused: playbackStatus === VCCueList.Paused

    ColumnLayout
    {
        id: sideFaderLayout
        visible: sideFaderMode === VCCueList.None ? false : true
        enabled: cueListObj ? !cueListObj.isDisabled : true
        height: parent.height
        width: UISettings.iconSizeDefault * 1.2

        property string labelSuffix: sideFaderMode === VCCueList.Crossfade ? "%" : ""
        property int playbackIndex: cueListObj ? cueListObj.playbackIndex : -1
        property int nextStepIndex: cueListObj ? cueListObj.nextStepIndex : -1
        property bool primaryTop: cueListObj ? cueListObj.primaryTop : true

        onNextStepIndexChanged: updateLabels()
        onPrimaryTopChanged: updateLabels()

        function updateLabels()
        {
            if (playbackIndex == -1)
            {
                topLabelBox.color = "transparent"
                topLabel.label = ""
                bottomLabelBox.color = "transparent"
                bottomLabel.label = ""
            }
            else
            {
                if (sideFaderMode === VCCueList.Steps)
                {
                    bottomLabelBox.color = "#C9772F"
                    bottomLabel.label = "#" + (playbackIndex + 1)
                }
                else
                {
                    topLabelBox.color = primaryTop ? "#C9772F" : UISettings.highlight
                    topLabel.label = "#" + ((primaryTop ? playbackIndex : nextStepIndex) + 1)
                    bottomLabelBox.color = primaryTop ? UISettings.highlight : "#C9772F"
                    bottomLabel.label = "#" + ((primaryTop ? nextStepIndex : playbackIndex) + 1)
                }
            }
        }

        RobotoText
        {
            height: UISettings.listItemHeight
            width: parent.width
            textHAlign: Text.AlignHCenter
            label: "" + sideFader.value + sideFaderLayout.labelSuffix
        }

        Rectangle
        {
            id: topLabelBox
            visible: sideFaderMode === VCCueList.Crossfade
            Layout.alignment: Qt.AlignHCenter
            height: UISettings.listItemHeight
            width: UISettings.iconSizeDefault
            color:  "transparent"
            border.width: 1
            border.color: UISettings.fgMain

            RobotoText
            {
                id: topLabel
                anchors.centerIn: parent
            }
        }

        QLCPlusFader
        {
            id: sideFader
            Layout.fillHeight: true
            Layout.alignment: Qt.AlignHCenter
            from: 0
            to: sideFaderMode === VCCueList.Crossfade ? 100 : 255
            value: cueListObj ? cueListObj.sideFaderLevel : 0
            onMoved: if (cueListObj) cueListObj.sideFaderLevel = value
        }

        Rectangle
        {
            id: bottomLabelBox
            height: UISettings.listItemHeight
            width: UISettings.iconSizeDefault
            Layout.alignment: Qt.AlignHCenter
            color: "transparent" // TODO
            border.width: 1
            border.color: UISettings.fgMain

            RobotoText
            {
                id: bottomLabel
                anchors.centerIn: parent
            }
        }

        RobotoText
        {
            visible: sideFaderMode === VCCueList.Crossfade
            height: UISettings.listItemHeight
            width: parent.width
            textHAlign: Text.AlignHCenter
            label: "" + (sideFader.to - sideFader.value) + sideFaderLayout.labelSuffix
        }
    }

    ColumnLayout
    {
        width: contentWidth - UISettings.radius * 2
        height: parent.height - UISettings.radius * 2
        x: (sideFaderLayout.visible ? sideFaderLayout.width : 0) + UISettings.radius
        y: UISettings.radius
        spacing: UISettings.radius

        ChaserWidget
        {
            id: chWidget
            //isSequence: ceContainer.isSequence
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: cueListObj ? cueListObj.stepsList : null
            // larger rows for touch; the running cue is marked in the warm accent
            rowHeight: UISettings.listItemHeight * 1.35
            stepFontSize: UISettings.textSizeDefault * 0.9
            liveColor: Qt.rgba(1, 0.70, 0.48, 0.22)
            liveMarkerColor: UISettings.accent
            playbackIndex: cueListObj ? cueListObj.playbackIndex : -1
            // Selah: the row GO fires next is marked, and a tap on a row arms it
            armMode: true
            nextIndex: cueListObj ? cueListObj.goIndex : -1
            onStepTapped: (index) => { if (cueListObj) cueListObj.stepTapped(index) }
            onStepDoubleTapped: (index) => { if (cueListObj) cueListObj.stepDoubleTapped(index) }
            //tempoType: chaserEditor.tempoType
            isRunning: playbackStatus === VCCueList.Playing ? true : false
            columnsWidths: cueListObj ? cueListObj.columnsWidths : []

            onIndexChanged: if (cueListObj && !cueListObj.isDisabled) cueListObj.playbackIndex = index
            //onStepValueChanged: chaserEditor.setStepSpeed(index, value, type)
            onNoteTextChanged: if (cueListObj) cueListObj.setStepNote(index, text)
            onAddFunctions: (list, index) =>
            {
                if (cueListObj)
                    cueListObj.addFunctions(list, index)
            }
            onEnterPressed: (list, index) =>
            {
                if (cueListObj && !cueListObj.isDisabled)
                    cueListObj.playCurrentStep()
            }
            onColumnsResized: (widths) =>
            {
                if (cueListObj)
                    cueListObj.columnsWidths = widths
            }

            states: [
                State
                {
                    when: chWidget.containsDrag
                    PropertyChanges
                    {
                        target: cueListRoot
                        color: UISettings.activeDropArea
                    }
                }
            ]
        }

        ProgressBar
        {
            id: progressBar
            value: progressValue
            //padding: 2

            background: Rectangle {
                implicitWidth: controlsRow.width
                implicitHeight: UISettings.iconSizeMedium / 2
                color: UISettings.bgControl
                radius: 3
            }

            contentItem: Item {
                implicitWidth: controlsRow.width
                implicitHeight: UISettings.iconSizeMedium / 2

                Rectangle {
                    width: progressBar.visualPosition * parent.width
                    height: parent.height
                    radius: 2
                    color: progressStatus === VCCueList.ProgressIdle ? "transparent" :
                           progressStatus === VCCueList.ProgressFadeIn ? "#C9772F" : UISettings.bgHover;
                }

                RobotoText
                {
                    anchors.centerIn: parent
                    fontSize: UISettings.textSizeDefault * 0.6
                    label: cueListRoot.recordNote !== "" ? cueListRoot.recordNote : progressText
                }
            }
        }

        Row
        {
            id: controlsRow
            Layout.fillWidth: true
            Layout.preferredHeight: cueListRoot.transportHeight
            spacing: UISettings.radius
            enabled: cueListObj ? !cueListObj.isDisabled : true

            property real unit: (width - spacing * 3) / 100

            IconButton
            {
                id: playbackBtn
                width: controlsRow.unit * 17
                height: cueListRoot.transportHeight
                faSource: (cueListObj && cueListObj.playbackLayout === VCCueList.PlayPauseStop) ?
                           (cueListRoot.playbackStatus === VCCueList.Stopped ||
                            cueListRoot.playbackStatus === VCCueList.Paused ? FontAwesome.fa_play : FontAwesome.fa_pause) :
                           (cueListRoot.playbackStatus === VCCueList.Stopped ? FontAwesome.fa_play : FontAwesome.fa_stop)
                faColor: cueListRoot.isPaused ? UISettings.accent : UISettings.fgMain
                onClicked: if (cueListObj) cueListObj.playClicked()
            }
            IconButton
            {
                id: stopBtn
                width: controlsRow.unit * 17
                height: cueListRoot.transportHeight
                faSource: (cueListObj && cueListObj.playbackLayout === VCCueList.PlayStopPause) ? FontAwesome.fa_pause : FontAwesome.fa_stop
                faColor: cueListRoot.isStopped ? UISettings.fgMedium : "#FF6B6B"
                onClicked: if (cueListObj) cueListObj.stopClicked()
            }
            IconButton
            {
                id: previousBtn
                width: controlsRow.unit * 20
                height: cueListRoot.transportHeight
                faSource: FontAwesome.fa_backward_step
                faColor: UISettings.fgMain
                onClicked: if (cueListObj) cueListObj.previousClicked()
            }
            // next cue: the key an operator presses most, so it is the largest and the warmest
            Rectangle
            {
                id: nextBtn
                width: controlsRow.unit * 46
                height: cueListRoot.transportHeight
                radius: UISettings.radius * 1.5
                color: goArea.pressed ? Qt.darker(UISettings.accent, 1.3) : UISettings.accent
                opacity: enabled ? 1 : 0.4
                scale: goArea.pressed ? 0.98 : 1.0

                Behavior on scale { NumberAnimation { duration: 70 } }

                Row
                {
                    anchors.centerIn: parent
                    spacing: nextBtn.height * 0.2

                    Text
                    {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("GO")
                        font.family: UISettings.robotoFontName
                        font.bold: true
                        font.pixelSize: nextBtn.height * 0.46
                        color: UISettings.fgOnAccent
                    }
                    Text
                    {
                        anchors.verticalCenter: parent.verticalCenter
                        text: FontAwesome.fa_forward_step
                        font.family: UISettings.fontAwesomeFontName
                        font.pixelSize: nextBtn.height * 0.36
                        color: UISettings.fgOnAccent
                    }
                }
                MouseArea
                {
                    id: goArea
                    anchors.fill: parent
                    onClicked: if (cueListObj) cueListObj.nextClicked()
                }
            }
        }

        // Selah: record keys. They act on the running cue.
        Row
        {
            id: recordRow
            visible: cueListRoot.recordKeys
            Layout.fillWidth: true
            Layout.preferredHeight: cueListRoot.recordHeight
            spacing: UISettings.radius
            enabled: cueListObj ? !cueListObj.isDisabled : true

            property real keyWidth: (width - spacing * 2) / 3
            property int keyFont: Math.min(UISettings.textSizeDefault, cueListRoot.recordHeight * 0.34)

            GenericButton
            {
                width: recordRow.keyWidth
                height: cueListRoot.recordHeight
                label: qsTr("Update cue")
                fontBold: true
                fontSize: recordRow.keyFont
                enabled: !cueListRoot.isStopped
                onClicked:
                {
                    if (cueListRoot.recordBlocked())
                        return
                    var idx = cueListObj.playbackIndex
                    // Selah: saved at once, with "Saved, Undo" in the tray: no question first
                    if (cueListObj.savesAtOnce())
                    {
                        cueListObj.updateRunningStep()
                        return
                    }
                    var popup = recordPopups.item.update
                    popup.cueIndex = idx
                    popup.message = qsTr("Replace cue %1, \"%2\", with the look on stage now?").arg(idx + 1).arg(cueListObj.stepName(idx))
                    popup.open()
                }
            }
            GenericButton
            {
                width: recordRow.keyWidth
                height: cueListRoot.recordHeight
                label: qsTr("New cue")
                fontBold: true
                fontSize: recordRow.keyFont
                onClicked:
                {
                    if (cueListRoot.recordBlocked())
                        return
                    var idx = cueListObj.playbackIndex
                    var where = (cueListRoot.isStopped || idx < 0) ?
                                qsTr("Name for the new cue. It is added at the end of the list.") :
                                qsTr("Name for the new cue. It is added after cue %1, \"%2\".").arg(idx + 1).arg(cueListObj.stepName(idx))
                    recordPopups.item.add.ask(cueListObj.suggestedStepName(), where)
                }
            }
            GenericButton
            {
                width: recordRow.keyWidth
                height: cueListRoot.recordHeight
                label: qsTr("Clear")
                fontBold: true
                fontSize: recordRow.keyFont
                onClicked: if (cueListObj) cueListObj.clearProgrammer()
            }
        }
    } // ColumnLayout
}
