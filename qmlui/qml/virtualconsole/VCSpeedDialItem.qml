/*
  Q Light Controller Plus
  VCSpeedDialItem.qml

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
import QtQuick.Controls

import org.qlcplus.classes 1.0
import "TimeUtils.js" as TimeUtils
import "."

VCWidgetItem
{
    id: speedRoot
    property VCSpeedDial speedObj: null
    property int vMask: speedObj ? speedObj.visibilityMask : VCSpeedDial.Nothing

    property var speedLabels: [ "", "", "1/16", "1/8", "1/4", "1/2", "1", "2", "4", "8", "16" ]

    property int currTime: speedObj ? speedObj.currentTime : 0

    clip: true

    onSpeedObjChanged:
    {
        setCommonProperties(speedObj)
    }

    onCurrTimeChanged:
    {
        var value = currTime
        var h = Math.floor(value / 3600000);
        value -= (h * 3600000);

        var m = Math.floor(value / 60000);
        value -= (m * 60000);

        var s = Math.floor(value / 1000);
        value -= (s * 1000);

        hoursSpin.value = h
        minutesSpin.value = m
        secondsSpin.value = s
        msSpin.value = value
    }

    function updateTime()
    {
        var newTime = 0
        if (hoursSpin.visible)
            newTime += hoursSpin.value * 3600000
        if (minutesSpin.visible)
            newTime += minutesSpin.value * 60000
        if (secondsSpin.visible)
            newTime += secondsSpin.value * 1000
        if (msSpin.visible)
            newTime += msSpin.value

        tapTimer.stop()
        speedObj.currentTime = newTime
    }

    Timer
    {
        id: tapTimer
        repeat: true
        running: false
        interval: speedObj ? speedObj.tapTimeValue : 500

        onTriggered:
        {
            if (tapButton.border.color == UISettings.bgMedium)
                tapButton.border.color = UISettings.accent
            else
                tapButton.border.color = UISettings.bgMedium
        }
    }

    Connections
    {
        target: speedObj
        function onTapTimeValueChanged()
        {
            if (speedObj.tapTimeValue > 0)
                tapTimer.restart()
            else
            {
                tapTimer.stop()
                tapButton.border.color = UISettings.bgMedium
            }
        }
    }

    // Selah: laid out for touch. Tap is the control used most, so it takes the full width and
    // the most height. The factors and the multiplier row share four equal columns under it.
    property real pad: UISettings.radius * 1.5
    property real keyHeight: UISettings.iconSizeDefault * 1.1
    property real keyFontSize: speedObj ? Math.max(UISettings.textSizeDefault, speedObj.font.pixelSize)
                                        : UISettings.textSizeDefault
    property real cellWidth: Math.max(1, Math.floor((width - pad * 5) / 4))
    property real ringWidth: Math.max(3, UISettings.radius * 0.75)

    component SpeedKey : GenericButton
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: speedRoot.cellWidth
        Layout.preferredHeight: speedRoot.keyHeight
        Layout.minimumHeight: UISettings.iconSizeDefault * 0.6
        radius: UISettings.radius * 1.5
        fontSize: speedRoot.keyFontSize
        fontBold: true
        bgColor: UISettings.bgLight
    }

    // a beat factor: the one in use carries the warm ring, like a lit key
    component FactorKey : SpeedKey
    {
        property int factor: VCSpeedDial.One
        property bool isCurrent: speedObj ? speedObj.currentFactor === factor : false

        visible: vMask & VCSpeedDial.Beats
        border.color: isCurrent ? UISettings.accent : UISettings.borderSoft
        border.width: isCurrent ? speedRoot.ringWidth : 1
        onClicked: if (speedObj) speedObj.currentFactor = factor
    }

    GridLayout
    {
        id: itemsLayout
        anchors.fill: parent
        anchors.margins: speedRoot.pad
        columnSpacing: speedRoot.pad
        rowSpacing: speedRoot.pad
        enabled: speedObj ? !speedObj.isDisabled : true

        columns: 4

        // widget name
        Text
        {
            visible: (speedObj && speedObj.caption.length) ? true : false
            Layout.columnSpan: itemsLayout.columns
            Layout.fillWidth: true
            font: speedObj ? speedObj.font : Qt.font({ family: UISettings.robotoFontName })
            text: speedObj ? speedObj.caption : ""
            color: speedRoot.textColor
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        // rotary dial
        QLCPlusKnob
        {
            property int lastValue: 0
            property int threshold: 50

            Layout.columnSpan: itemsLayout.columns
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: speedRoot.keyHeight * 3
            visible: vMask & VCSpeedDial.Dial
            drawOuterLevel: false
            from: 0
            to: 1000
            wrap: true

            function updateCurrentTime()
            {
                if (speedObj)
                {
                    var diff = value - lastValue

                    // handle wrapping
                    if (diff > threshold)
                        diff = -stepSize;
                    else if (diff < (-threshold))
                        diff = stepSize;

                    lastValue = value
                    tapTimer.stop()
                    speedObj.currentTime += diff
                }
            }

            onMoved: updateCurrentTime()
        }

        // tap: the ring blinks in the tapped tempo
        SpeedKey
        {
            id: tapButton
            Layout.columnSpan: itemsLayout.columns
            Layout.preferredWidth: -1
            Layout.preferredHeight: speedRoot.keyHeight * 2.4
            Layout.minimumHeight: UISettings.iconSizeDefault

            label: qsTr("Tap")
            fontSize: speedRoot.keyFontSize * 1.6
            border.width: speedRoot.ringWidth
            border.color: UISettings.bgMedium
            visible: vMask & VCSpeedDial.Tap

            onClicked: function(mouseButton)
            {
                /* right click resets the current TAP time */
                if (mouseButton === Qt.RightButton)
                {
                    if (speedObj)
                        speedObj.resetTap()
                }
                else
                {
                    if (speedObj)
                        speedObj.tap()
                }
            }
        }

        // beat factors
        FactorKey { label: "1/16"; factor: VCSpeedDial.OneSixteenth }
        FactorKey { label: "1/8"; factor: VCSpeedDial.OneEighth }
        FactorKey { label: "1/4"; factor: VCSpeedDial.OneFourth }
        FactorKey { label: "1/2"; factor: VCSpeedDial.Half }
        FactorKey { label: "2"; factor: VCSpeedDial.Two }
        FactorKey { label: "4"; factor: VCSpeedDial.Four }
        FactorKey { label: "8"; factor: VCSpeedDial.Eight }
        FactorKey { label: "16"; factor: VCSpeedDial.Sixteen }

        // time fields
        RowLayout
        {
            visible: vMask & VCSpeedDial.Hours | vMask & VCSpeedDial.Minutes | vMask & VCSpeedDial.Seconds | vMask & VCSpeedDial.Milliseconds
            Layout.columnSpan: itemsLayout.columns
            Layout.fillWidth: true
            height: UISettings.listItemHeight

            CustomSpinBox
            {
                id: hoursSpin
                Layout.fillWidth: true
                visible: vMask & VCSpeedDial.Hours
                from: 0
                to: 999
                suffix: "h"
                onValueModified: updateTime()
            }
            CustomSpinBox
            {
                id: minutesSpin
                Layout.fillWidth: true
                visible: vMask & VCSpeedDial.Minutes
                from: 0
                to: 59
                suffix: "m"
                onValueModified: updateTime()
            }
            CustomSpinBox
            {
                id: secondsSpin
                Layout.fillWidth: true
                visible: vMask & VCSpeedDial.Seconds
                from: 0
                to: 59
                suffix: "s"
                onValueModified: updateTime()
            }
            CustomSpinBox
            {
                id: msSpin
                Layout.fillWidth: true
                visible: vMask & VCSpeedDial.Milliseconds
                from: 0
                to: 999
                suffix: "ms"
                onValueModified: updateTime()
            }
        }

        // multiplier row: slower, the factor and time in use, faster, back to 1x
        SpeedKey
        {
            label: "-"
            visible: vMask & VCSpeedDial.Multipliers
            onClicked:
            {
                if (speedObj)
                    speedObj.decreaseSpeedFactor();
            }
        }

        Item
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: speedRoot.cellWidth
            Layout.preferredHeight: speedRoot.keyHeight
            visible: vMask & VCSpeedDial.Multipliers

            Column
            {
                anchors.centerIn: parent
                width: parent.width

                Text
                {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    font.family: UISettings.robotoFontName
                    font.pixelSize: speedRoot.keyFontSize
                    font.bold: true
                    color: speedRoot.textColor
                    text: speedObj ? speedLabels[speedObj.currentFactor] + "x" : ""
                }
                Text
                {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    font.family: UISettings.robotoFontName
                    font.pixelSize: speedRoot.keyFontSize * 0.8
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 9
                    color: UISettings.fgMedium
                    text: speedObj ? TimeUtils.timeToQlcString(speedObj.currentTime, QLCFunction.Time) : ""
                }
            }
        }

        SpeedKey
        {
            label: "+"
            visible: vMask & VCSpeedDial.Multipliers
            onClicked:
            {
                if (speedObj)
                    speedObj.increaseSpeedFactor();
            }
        }

        SpeedKey
        {
            label: "1x"
            visible: vMask & VCSpeedDial.Multipliers
            onClicked:
            {
                if (speedObj)
                    speedObj.currentFactor = VCSpeedDial.One
            }
        }

        SpeedKey
        {
            Layout.columnSpan: itemsLayout.columns
            Layout.preferredWidth: -1
            label: qsTr("Apply")
            visible: vMask & VCSpeedDial.Apply
            onClicked:
            {
                if (speedObj)
                    speedObj.applyFunctionsTime(true)
            }
        }

        Flow
        {
            Layout.columnSpan: itemsLayout.columns
            Layout.fillWidth: true
            spacing: speedRoot.pad
            visible: speedObj && speedObj.presetsList && speedObj.presetsList.length > 0

            Repeater
            {
                model: speedObj ? speedObj.presetsList : []

                GenericButton
                {
                    property bool isCurrent: speedObj && speedObj.currentTime === modelData.value

                    height: speedRoot.keyHeight
                    width: Math.max(UISettings.iconSizeDefault * 2, contentWidth + speedRoot.pad * 3)
                    radius: UISettings.radius * 1.5
                    fontSize: speedRoot.keyFontSize
                    label: modelData.name
                    bgColor: UISettings.bgLight
                    border.color: isCurrent ? UISettings.accent : UISettings.borderSoft
                    border.width: isCurrent ? speedRoot.ringWidth : 1
                    onClicked:
                    {
                        if (speedObj)
                            speedObj.currentTime = modelData.value
                    }
                }
            }
        }
    }

    DropArea
    {
        id: dropArea
        anchors.fill: parent
        z: 2 // this area must be above the VCWidget resize controls
        keys: [ "function" ]

        onDropped:
        {
            // attach functions here
            if (drag.source.hasOwnProperty("fromFunctionManager"))
            {
                for (var i = 0; i < drag.source.itemsList.length; i++)
                    speedObj.addFunction(drag.source.itemsList[i])
            }
        }

        states: [
            State
            {
                when: dropArea.containsDrag
                PropertyChanges
                {
                    target: speedRoot
                    color: UISettings.activeDropArea
                }
            }
        ]
    }
}
