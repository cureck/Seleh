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

    /* Selah: the service look (cards for "Now" and "Next", rows that fit, hold to stop) */
    property bool showCards: cueListObj ? cueListObj.showCards : false
    property bool fitRows: cueListObj ? cueListObj.fitRows : false
    property bool holdToStop: cueListObj ? cueListObj.holdToStop : false
    property int stepsCount: cueListObj ? cueListObj.stepsCount : 0
    property real cardHeight: UISettings.iconSizeDefault * 3.2
    property int nowIndex: (cueListObj && playbackStatus !== VCCueList.Stopped) ? cueListObj.playbackIndex : -1
    property int nextIndex: cueListObj ? cueListObj.goIndex : -1
    /* bumped when a look was stored or put back, so the cards read it again */
    property int cardRev: 0

    Connections
    {
        target: safetyNet
        function onSavedChanged() { cueListRoot.cardRev++ }
    }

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
        // Selah: in Practice nothing is stored, and no question is asked about it either
        if (safetyNet.storeBlocked())
            return true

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

        /* Selah: the cue that is on stage now and the cue GO brings next, each with its
           note and a few swatches read from the cue itself */
        RowLayout
        {
            id: cardsRow
            visible: cueListRoot.showCards
            Layout.fillWidth: true
            Layout.preferredHeight: cueListRoot.cardHeight
            spacing: UISettings.radius * 2

            Repeater
            {
                model: 2
                Rectangle
                {
                    id: cueCard
                    objectName: index === 0 ? "cueCardNow" : "cueCardNext"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    Layout.fillHeight: true
                    radius: UISettings.radius * 1.5
                    color: index === 0 ? Qt.rgba(1, 0.70, 0.48, 0.16) : UISettings.bgControl
                    border.width: 1
                    border.color: index === 0 ? UISettings.accent : UISettings.highlight

                    readonly property int cueIndex: index === 0 ? cueListRoot.nowIndex : cueListRoot.nextIndex
                    // stepsList in the binding: the card follows a cue that was renamed, added or updated
                    readonly property var card: (cueListObj && cueIndex >= 0 && cueListObj.stepsList && cueListRoot.cardRev >= 0)
                                                ? cueListObj.stepCard(cueIndex) : ({})
                    readonly property bool hasCue: cueIndex >= 0 && card.name !== undefined

                    ColumnLayout
                    {
                        anchors.fill: parent
                        anchors.margins: UISettings.radius * 2
                        spacing: 1

                        Text
                        {
                            Layout.fillWidth: true
                            text: index === 0 ? qsTr("Now") : qsTr("Next")
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 0.8
                            font.bold: true
                            color: index === 0 ? UISettings.accent : UISettings.fgLight
                        }
                        Text
                        {
                            objectName: index === 0 ? "cueCardNowName" : "cueCardNextName"
                            Layout.fillWidth: true
                            property string label: cueCard.hasCue ? (cueCard.card.number + "  " + cueCard.card.name)
                                                                  : (index === 0 ? qsTr("No cue is running") : qsTr("End of the list"))
                            text: label
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 1.25
                            font.bold: true
                            color: cueCard.hasCue ? UISettings.fgMain : UISettings.fgMedium
                            elide: Text.ElideRight
                        }
                        /* the note takes the room that is left, and is cut short rather than drawn over the swatches */
                        Text
                        {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            text: cueCard.hasCue ? cueCard.card.note : ""
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 0.85
                            color: UISettings.fgLight
                            wrapMode: Text.Wrap
                            maximumLineCount: Math.max(1, Math.floor(height / (font.pixelSize * 1.25)))
                            elide: Text.ElideRight
                        }

                        /* the look, in a few swatches along the bottom edge. On a narrow card the
                           row is drawn smaller rather than cut off */
                        Item
                        {
                            id: swatchBox
                            Layout.fillWidth: true
                            Layout.preferredHeight: UISettings.textSizeDefault * 1.3
                            visible: cueCard.hasCue && cueCard.card.swatches !== undefined && cueCard.card.swatches.length > 0

                        Row
                        {
                            id: swatchRow
                            height: parent.height
                            spacing: UISettings.radius * 2.5
                            transformOrigin: Item.Left
                            scale: implicitWidth > swatchBox.width && implicitWidth > 0 ? swatchBox.width / implicitWidth : 1.0

                            Repeater
                            {
                                model: cueCard.hasCue && cueCard.card.swatches ? cueCard.card.swatches : []
                                Row
                                {
                                    spacing: 5
                                    Rectangle
                                    {
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: UISettings.textSizeDefault * 1.3
                                        height: width
                                        radius: 4
                                        border.width: 1
                                        border.color: UISettings.bgLighter
                                        // a level is shown as a grey as bright as the level; a colour as the colour
                                        color: !modelData.known ? "transparent"
                                               : (modelData.kind === "Level" ? Qt.rgba(1, 1, 1, Math.max(0.06, modelData.level / 100))
                                                                             : (modelData.level > 0 ? modelData.colour : "#000000"))
                                    }
                                    Text
                                    {
                                        anchors.verticalCenter: parent.verticalCenter
                                        property string label: modelData.name + " " + (modelData.known ? (modelData.level > 0 ? modelData.level + "%" : qsTr("off")) : "\u2013")
                                        text: label
                                        font.family: UISettings.robotoFontName
                                        font.pixelSize: UISettings.textSizeDefault * 0.8
                                        color: UISettings.fgLight
                                    }
                                }
                            }
                        }
                        }
                    }
                }
            }
        }

        ChaserWidget
        {
            id: chWidget
            //isSequence: ceContainer.isSequence
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: cueListObj ? cueListObj.stepsList : null
            showFooter: !cueListRoot.fitRows
            // larger rows for touch; the running cue is marked in the warm accent.
            // Selah: with "fit rows" every cue is on screen at once
            rowHeight: cueListRoot.fitRows && cueListRoot.stepsCount > 0
                       ? Math.max(UISettings.listItemHeight * 0.8,
                                  Math.min(UISettings.listItemHeight * 1.8, Math.floor((height - headerHeight - footerHeight - 2) / cueListRoot.stepsCount)))
                       : UISettings.listItemHeight * 1.35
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
                objectName: "cuePlayKey"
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
                objectName: "cueStopKey"
                width: controlsRow.unit * 17
                height: cueListRoot.transportHeight
                faSource: (cueListObj && cueListObj.playbackLayout === VCCueList.PlayStopPause) ? FontAwesome.fa_pause : FontAwesome.fa_stop
                faColor: cueListRoot.isStopped ? UISettings.fgMedium : "#FF6B6B"
                onClicked: if (cueListObj && !cueListRoot.holdToStop) cueListObj.stopClicked()

                /* Selah: with "hold to stop" the key has to be held for a second. A bar fills
                   while it is held; a short touch only says what to do */
                Rectangle
                {
                    visible: cueListRoot.holdToStop && stopHold.pressed
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    height: Math.max(4, parent.height * 0.12)
                    width: parent.width * stopHold.progress
                    radius: 2
                    color: "#FF6B6B"
                }

                MouseArea
                {
                    id: stopHold
                    objectName: "cueStopHold"
                    anchors.fill: parent
                    enabled: cueListRoot.holdToStop
                    visible: enabled

                    property real progress: 0
                    property bool fired: false

                    onPressed:
                    {
                        fired = false
                        progress = 0
                        holdAnim.restart()
                    }
                    onReleased:
                    {
                        holdAnim.stop()
                        if (!fired && !cueListRoot.isStopped)
                            cueListRoot.showRecordNote(qsTr("Hold the stop key for a second to stop the cue list"))
                        progress = 0
                    }
                    onCanceled: { holdAnim.stop(); progress = 0 }

                    NumberAnimation
                    {
                        id: holdAnim
                        target: stopHold
                        property: "progress"
                        from: 0
                        to: 1
                        duration: 1000
                        onFinished:
                        {
                            if (stopHold.pressed && cueListObj)
                            {
                                stopHold.fired = true
                                cueListObj.stopClicked()
                            }
                        }
                    }
                }
            }
            IconButton
            {
                id: previousBtn
                objectName: "cueBackKey"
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
                objectName: "cueGoKey"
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
