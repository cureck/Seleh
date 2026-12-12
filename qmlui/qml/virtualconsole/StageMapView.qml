/*
  Selah
  StageMapView.qml

  Modified for Selah (2026): new file.

  The stage map: the rig seen from above. Marks are picked with a finger, or a
  whole group with one key, and the panel on the right sets level, colour, beam
  and aim. What is set is a take-over, listed in the tray below.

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

import "."

Rectangle
{
    id: mapRoot
    objectName: "stageMapView"
    color: UISettings.bgStrong

    /* "Why is that light on?": a touch on a mark asks about it instead of picking it,
       and the keys and the panel that change things are put away */
    property bool askMode: false
    signal asked(var answer)

    function touched(id)
    {
        if (askMode)
            asked(askConsole.whyLight(id))
        else
            stageMap.tapMark(id)
    }

    /* the smallest mark a finger can pick with confidence */
    readonly property real markSize: Math.max(UISettings.iconSizeDefault * 1.35, 56)
    readonly property real gap: UISettings.iconSizeDefault * 0.25
    readonly property var colours: [
        { name: qsTr("Red"), value: "#FF0000" }, { name: qsTr("Orange"), value: "#FF6A00" },
        { name: qsTr("Amber"), value: "#FFB000" }, { name: qsTr("Yellow"), value: "#FFE600" },
        { name: qsTr("Green"), value: "#00FF00" }, { name: qsTr("Teal"), value: "#00FFA0" },
        { name: qsTr("Cyan"), value: "#00FFFF" }, { name: qsTr("Blue"), value: "#0000FF" },
        { name: qsTr("Purple"), value: "#8000FF" }, { name: qsTr("Magenta"), value: "#FF00FF" },
        { name: qsTr("Pink"), value: "#FF4FA0" }, { name: qsTr("White"), value: "#FFFFFF" }
    ]

    /* dark letters on a light mark, light letters on a dark one */
    function inkFor(colour)
    {
        if (colour === undefined || colour === "" || colour.length < 7)
            return "#101216"
        var r = parseInt(colour.substring(1, 3), 16), g = parseInt(colour.substring(3, 5), 16), b = parseInt(colour.substring(5, 7), 16)
        return (0.299 * r + 0.587 * g + 0.114 * b) > 140 ? "#101216" : "#FFFFFF"
    }

    /* a tap that lands on more than one mark asks which one is meant */
    function tapAt(px, py)
    {
        var hit = []
        var list = stageMap.marks
        for (var i = 0; i < list.length; i++)
        {
            var cx = list[i].x * plan.width
            var cy = list[i].y * plan.height
            if (Math.abs(px - cx) <= markSize / 2 && Math.abs(py - cy) <= markSize / 2)
                hit.push(list[i])
        }
        if (hit.length === 1)
        {
            mapRoot.touched(hit[0].id)
        }
        else if (hit.length > 1)
        {
            pickList.candidates = hit
            pickList.open()
        }
    }

    // a touch on the map never reaches the page underneath
    MouseArea { anchors.fill: parent }

    /* ---------------- group keys ---------------- */
    Flow
    {
        id: groupRow
        visible: !mapRoot.askMode
        height: visible ? implicitHeight : 0
        anchors.left: parent.left
        anchors.right: panel.left
        anchors.top: parent.top
        anchors.margins: mapRoot.gap
        spacing: mapRoot.gap

        Repeater
        {
            model: stageMap.groups
            Rectangle
            {
                objectName: "mapGroup" + index
                height: UISettings.iconSizeDefault * 1.3
                width: Math.max(groupText.implicitWidth + height * 0.8, height * 1.9)
                radius: UISettings.radius * 1.5
                color: groupArea.pressed ? UISettings.highlightPressed
                                         : (modelData.selected ? UISettings.accent : UISettings.bgControl)
                border.width: 1
                border.color: modelData.selected ? UISettings.accent : UISettings.bgLight

                Text
                {
                    id: groupText
                    anchors.centerIn: parent
                    property string label: modelData.name
                    text: label
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.15
                    font.bold: true
                    color: modelData.selected && !groupArea.pressed ? UISettings.fgOnAccent : UISettings.fgMain
                }
                MouseArea
                {
                    id: groupArea
                    anchors.fill: parent
                    onClicked: stageMap.tapGroup(modelData.name)
                }
            }
        }
    }

    /* ---------------- the plan ---------------- */
    Rectangle
    {
        id: planFrame
        anchors.left: parent.left
        anchors.right: mapRoot.askMode ? parent.right : panel.left
        anchors.top: groupRow.bottom
        anchors.bottom: parent.bottom
        anchors.margins: mapRoot.gap
        radius: UISettings.radius * 2
        color: UISettings.bgStronger
        border.width: 1
        border.color: UISettings.borderSoft
        clip: true

        Item
        {
            id: plan
            objectName: "stageMapPlan"
            anchors.fill: parent
            anchors.margins: mapRoot.markSize * 0.62

            Repeater
            {
                model: stageMap.captions
                Text
                {
                    x: modelData.x * plan.width - width / 2
                    y: modelData.y * plan.height - height / 2
                    text: modelData.text
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 0.9
                    color: UISettings.fgMedium
                }
            }

            Repeater
            {
                model: stageMap.marks
                Item
                {
                    id: mark
                    objectName: "mapMark_" + modelData.id
                    x: modelData.x * plan.width - width / 2
                    y: modelData.y * plan.height - height / 2
                    width: mapRoot.markSize
                    height: mapRoot.markSize

                    Rectangle
                    {
                        id: body
                        anchors.centerIn: parent
                        width: parent.width * 0.86
                        height: width
                        // a mover is round, a batten or a strip is a bar, anything else a rounded square
                        radius: modelData.shape === "mover" ? width / 2
                                : (modelData.shape === "bar" ? width * 0.12 : width * 0.24)
                        scale: modelData.shape === "bar" ? 1.0 : 1.0
                        color: modelData.taken && modelData.colour !== "" ? modelData.colour
                               : (modelData.taken ? UISettings.fgMain : UISettings.bgControl)
                        border.width: modelData.selected ? 4 : 1
                        border.color: modelData.selected ? UISettings.accent : UISettings.bgLighter
                    }
                    // the ring of a picked mark stays at full strength over a dimmed body
                    Rectangle
                    {
                        visible: modelData.selected
                        anchors.centerIn: parent
                        width: body.width + 8
                        height: width
                        radius: body.radius + 4
                        color: "transparent"
                        border.width: 3
                        border.color: UISettings.accent
                    }
                    Text
                    {
                        anchors.centerIn: parent
                        width: body.width - 6
                        horizontalAlignment: Text.AlignHCenter
                        property string label: modelData.label
                        text: label
                        font.family: UISettings.robotoFontName
                        font.pixelSize: UISettings.textSizeDefault * 0.72
                        font.bold: true
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        lineHeight: 0.9
                        color: modelData.taken ? mapRoot.inkFor(modelData.colour) : UISettings.fgMain
                    }
                    // how far up the map holds the mark
                    Rectangle
                    {
                        visible: modelData.taken && modelData.level >= 0
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.top: body.bottom
                        anchors.topMargin: 3
                        width: body.width
                        height: 5
                        radius: 2
                        color: UISettings.bgControl
                        Rectangle
                        {
                            width: parent.width * Math.max(0, modelData.level) / 100
                            height: parent.height
                            radius: 2
                            color: UISettings.accent
                        }
                    }
                    // more than one light behind a mark
                    Text
                    {
                        visible: modelData.count > 1
                        anchors.right: body.right
                        anchors.bottom: body.bottom
                        anchors.margins: 3
                        text: "×" + modelData.count
                        font.family: UISettings.robotoFontName
                        font.pixelSize: UISettings.textSizeDefault * 0.6
                        color: modelData.taken ? mapRoot.inkFor(modelData.colour) : UISettings.fgMedium
                    }
                }
            }

            MouseArea
            {
                anchors.fill: parent
                anchors.margins: -mapRoot.markSize * 0.6
                onClicked: (mouse) => mapRoot.tapAt(mouse.x - mapRoot.markSize * 0.6, mouse.y - mapRoot.markSize * 0.6)
            }
        }
    }

    /* ---------------- the panel ---------------- */
    Rectangle
    {
        id: panel
        objectName: "stageMapPanel"
        visible: !mapRoot.askMode
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: Math.min(parent.width * 0.3, UISettings.bigItemHeight * 4.4)
        color: UISettings.bgMedium

        ColumnLayout
        {
            anchors.fill: parent
            anchors.margins: mapRoot.gap * 1.5
            spacing: mapRoot.gap

            Text
            {
                objectName: "mapSelectionName"
                Layout.fillWidth: true
                property string label: stageMap.selectedCount === 0 ? qsTr("Pick lights on the map, or a group above")
                                                                  : stageMap.selectionName
                text: label
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * (stageMap.selectedCount === 0 ? 1.1 : 1.4)
                font.bold: stageMap.selectedCount > 0
                color: stageMap.selectedCount === 0 ? UISettings.fgMedium : UISettings.fgMain
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }

            /* level: the bar is dragged from where it stands, so a touch never makes a light jump */
            ColumnLayout
            {
                visible: stageMap.selectedCount > 0 && stageMap.canLevel
                Layout.fillWidth: true
                spacing: 4

                Text
                {
                    objectName: "mapLevelText"
                    property string label: stageMap.level >= 0 ? qsTr("Level %1%").arg(stageMap.level) : qsTr("Level")
                    text: label
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault
                    color: UISettings.fgLight
                }
                Rectangle
                {
                    id: levelBar
                    objectName: "mapLevelBar"
                    Layout.fillWidth: true
                    Layout.preferredHeight: UISettings.iconSizeDefault * 1.3
                    radius: UISettings.radius * 1.5
                    color: UISettings.bgControl
                    border.width: 1
                    border.color: UISettings.bgLight
                    clip: true

                    Rectangle
                    {
                        width: parent.width * Math.max(0, stageMap.level) / 100
                        height: parent.height
                        radius: parent.radius
                        color: UISettings.accent
                        opacity: 0.85
                    }
                    MouseArea
                    {
                        anchors.fill: parent
                        property real fromX: 0
                        property int fromLevel: 0
                        onPressed: (mouse) => { fromX = mouse.x; fromLevel = Math.max(0, stageMap.level) }
                        onPositionChanged: (mouse) =>
                        {
                            var to = Math.round(fromLevel + (mouse.x - fromX) / width * 100)
                            to = Math.max(0, Math.min(100, to))
                            if (to !== stageMap.level)
                                stageMap.setLevel(to)
                        }
                    }
                }
                RowLayout
                {
                    Layout.fillWidth: true
                    spacing: mapRoot.gap
                    Repeater
                    {
                        model: [0, 25, 50, 75, 100]
                        SelahKey
                        {
                            objectName: "mapLevel" + modelData
                            implicitHeight: UISettings.iconSizeDefault * 1.1
                            textScale: 1.0
                            label: modelData === 0 ? qsTr("Off") : (modelData === 100 ? qsTr("Full") : modelData + "%")
                            onClicked: stageMap.setLevel(modelData)
                        }
                    }
                }
            }

            /* colour */
            GridLayout
            {
                visible: stageMap.selectedCount > 0 && stageMap.canColour
                Layout.fillWidth: true
                columns: 6
                columnSpacing: mapRoot.gap * 0.6
                rowSpacing: mapRoot.gap * 0.6

                Repeater
                {
                    model: mapRoot.colours
                    Rectangle
                    {
                        objectName: "mapColour" + index
                        Layout.fillWidth: true
                        Layout.preferredHeight: UISettings.iconSizeDefault * 1.15
                        radius: UISettings.radius * 1.5
                        color: modelData.value
                        border.width: 1
                        border.color: UISettings.bgLighter
                        scale: colourArea.pressed ? 0.94 : 1.0
                        // found by the tests and read by a screen reader
                        property string label: modelData.name
                        MouseArea
                        {
                            id: colourArea
                            anchors.fill: parent
                            onClicked: stageMap.setColour(modelData.value)
                        }
                    }
                }
            }

            /* warm and cool white */
            RowLayout
            {
                visible: stageMap.selectedCount > 0 && stageMap.canWhite
                Layout.fillWidth: true
                spacing: mapRoot.gap
                SelahKey { objectName: "mapWhiteWarm"; implicitHeight: UISettings.iconSizeDefault * 1.1; textScale: 1.0; label: qsTr("Warm"); onClicked: stageMap.setWhite("warm") }
                SelahKey { objectName: "mapWhiteNeutral"; implicitHeight: UISettings.iconSizeDefault * 1.1; textScale: 1.0; label: qsTr("Neutral"); onClicked: stageMap.setWhite("neutral") }
                SelahKey { objectName: "mapWhiteCool"; implicitHeight: UISettings.iconSizeDefault * 1.1; textScale: 1.0; label: qsTr("Cool"); onClicked: stageMap.setWhite("cool") }
            }

            /* beam */
            RowLayout
            {
                visible: stageMap.selectedCount > 0 && stageMap.canBeam
                Layout.fillWidth: true
                spacing: mapRoot.gap
                Text
                {
                    property string label: stageMap.beam >= 0 ? qsTr("Beam %1%").arg(stageMap.beam) : qsTr("Beam")
                    text: label
                    Layout.preferredWidth: UISettings.bigItemHeight * 1.1
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault
                    color: UISettings.fgLight
                }
                SelahKey { objectName: "mapBeamNarrow"; implicitHeight: UISettings.iconSizeDefault * 1.1; textScale: 1.0; label: qsTr("Narrower"); onClicked: stageMap.setBeam(Math.max(0, stageMap.beam) - 10) }
                SelahKey { objectName: "mapBeamWide"; implicitHeight: UISettings.iconSizeDefault * 1.1; textScale: 1.0; label: qsTr("Wider"); onClicked: stageMap.setBeam(Math.max(0, stageMap.beam) + 10) }
            }

            /* aim: four keys that move a little, and the places stored in the show */
            ColumnLayout
            {
                visible: stageMap.selectedCount > 0 && stageMap.canAim
                Layout.fillWidth: true
                spacing: mapRoot.gap * 0.6

                Text
                {
                    text: qsTr("Aim")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault
                    color: UISettings.fgLight
                }
                GridLayout
                {
                    Layout.fillWidth: true
                    columns: 4
                    columnSpacing: mapRoot.gap * 0.6
                    rowSpacing: mapRoot.gap * 0.6
                    SelahKey { objectName: "mapAimLeft"; implicitHeight: UISettings.iconSizeDefault * 1.1; textScale: 1.3; label: "←"; onClicked: stageMap.nudge(-3, 0) }
                    SelahKey { objectName: "mapAimRight"; implicitHeight: UISettings.iconSizeDefault * 1.1; textScale: 1.3; label: "→"; onClicked: stageMap.nudge(3, 0) }
                    SelahKey { objectName: "mapAimUp"; implicitHeight: UISettings.iconSizeDefault * 1.1; textScale: 1.3; label: "↑"; onClicked: stageMap.nudge(0, -3) }
                    SelahKey { objectName: "mapAimDown"; implicitHeight: UISettings.iconSizeDefault * 1.1; textScale: 1.3; label: "↓"; onClicked: stageMap.nudge(0, 3) }
                }
                Flow
                {
                    Layout.fillWidth: true
                    spacing: mapRoot.gap * 0.6
                    Repeater
                    {
                        model: stageMap.targets
                        Rectangle
                        {
                            objectName: "mapTarget" + index
                            height: UISettings.iconSizeDefault * 1.1
                            width: Math.max(targetText.implicitWidth + height * 0.7, height * 1.8)
                            radius: UISettings.radius * 1.5
                            color: targetArea.pressed ? UISettings.highlightPressed : UISettings.bgControl
                            border.width: 1
                            border.color: UISettings.bgLight
                            Text
                            {
                                id: targetText
                                anchors.centerIn: parent
                                property string label: modelData
                                text: label
                                font.family: UISettings.robotoFontName
                                font.pixelSize: UISettings.textSizeDefault
                                font.bold: true
                                color: UISettings.fgMain
                            }
                            MouseArea
                            {
                                id: targetArea
                                anchors.fill: parent
                                onClicked: stageMap.aimAt(modelData)
                            }
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }

            Text
            {
                Layout.fillWidth: true
                visible: stageMap.selectedCount > 0
                text: qsTr("What you set here sits on top of the cue until you give it back. Nothing is stored in the show.")
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 0.85
                color: UISettings.fgMedium
                wrapMode: Text.Wrap
            }

            RowLayout
            {
                Layout.fillWidth: true
                spacing: mapRoot.gap
                SelahKey
                {
                    objectName: "mapClear"
                    enabled: stageMap.selectedCount > 0
                    implicitHeight: UISettings.iconSizeDefault * 1.3
                    textScale: 1.1
                    label: qsTr("Pick nothing")
                    onClicked: stageMap.clearSelection()
                }
                SelahKey
                {
                    objectName: "mapGiveBack"
                    enabled: stageMap.selectionTaken
                    primary: stageMap.selectionTaken
                    implicitHeight: UISettings.iconSizeDefault * 1.3
                    textScale: 1.1
                    label: qsTr("Give back")
                    onClicked: stageMap.releaseSelection()
                }
            }
        }
    }

    /* ---------------- which one? ---------------- */
    Popup
    {
        id: pickList
        objectName: "mapPickList"
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        padding: UISettings.iconSizeDefault * 0.5
        property var candidates: []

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
                spacing: mapRoot.gap
                Text
                {
                    text: qsTr("Which one?")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.4
                    font.bold: true
                    color: UISettings.fgMain
                }
                Repeater
                {
                    model: pickList.candidates
                    SelahKey
                    {
                        objectName: "mapPick" + index
                        Layout.preferredWidth: UISettings.bigItemHeight * 3
                        implicitHeight: UISettings.iconSizeDefault * 1.3
                        textScale: 1.1
                        label: modelData.label
                        onClicked:
                        {
                            pickList.close()
                            mapRoot.touched(modelData.id)
                        }
                    }
                }
            }
    }
}
