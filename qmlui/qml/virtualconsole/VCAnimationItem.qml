/*
  Q Light Controller Plus
  VCAnimationItem.qml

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
import "."

VCWidgetItem
{
    id: animationRoot
    property VCAnimation animationObj: null
    clip: true

    // side of a swatch and height of a preset key: sized for touch
    property real keySize: UISettings.iconSizeDefault * 1.2
    // width available to a row of preset keys. Taken from the widget itself and not from the
    // Flow, whose own size depends on the keys (that would be a layout loop)
    property real presetRowWidth: Math.max(0, animationRoot.width - UISettings.radius * 3)
    // named presets share the row evenly: as many as fit at a finger-sized width, four at most
    property real presetGap: UISettings.radius * 1.5
    property int presetsPerRow: Math.max(1, Math.min(4, Math.floor((presetRowWidth + presetGap) /
                                                                   (UISettings.iconSizeDefault * 2 + presetGap))))
    property real presetKeyWidth: Math.max(UISettings.iconSizeDefault,
                                           Math.floor((presetRowWidth - presetGap * (presetsPerRow - 1)) / presetsPerRow) - 1)

    function colorControlVisible(index)
    {
        return true
    }

    function presetButtonLabel(presetData)
    {
        if (!presetData)
            return ""

        switch (presetData.typeString)
        {
            case "Animation": return presetData.resource
            case "Text": return presetData.resource
            // Color/Reset buttons rely on the swatch color, keep them compact
            default: return ""
        }
    }

    function toggleColorTool(colorTool, button)
    {
        if (!colorTool || !button)
            return

        var popupParent = virtualConsole ? virtualConsole.currentPageItem() : null
        if (!popupParent)
            popupParent = animationRoot.parent
        if (!popupParent)
            return

        for (var i = 0; i < colorsRepeater.count; i++)
        {
            var repItem = colorsRepeater.itemAt(i)
            if (!repItem || !repItem.colorTool || repItem.colorTool === colorTool)
                continue
            repItem.colorTool.visible = false
        }

        colorTool.parent = popupParent
        colorTool.z = 10000

        var posInPage = button.mapToItem(popupParent, 0, button.height)
        var toolWidth = Math.max(colorTool.width, colorTool.implicitWidth)
        var toolHeight = Math.max(colorTool.height, colorTool.implicitHeight)
        var belowY = posInPage.y
        var aboveY = posInPage.y - button.height - toolHeight
        var preferredY = (belowY + toolHeight <= popupParent.height) ? belowY : aboveY

        colorTool.x = Math.max(0, Math.min(posInPage.x, popupParent.width - toolWidth))
        colorTool.y = Math.max(0, Math.min(preferredY, popupParent.height - toolHeight))
        colorTool.visible = !colorTool.visible
    }

    onAnimationObjChanged:
    {
        setCommonProperties(animationObj)
    }

    GridLayout
    {
        id: itemsLayout
        anchors.fill: parent
        anchors.margins: UISettings.radius * 1.5
        columnSpacing: UISettings.radius * 1.5
        rowSpacing: UISettings.radius * 1.5
        enabled: animationObj ? !animationObj.isDisabled : true

        // color tools are reparented to the page, so hide them explicitly
        onEnabledChanged:
        {
            if (enabled)
                return

            for (var i = 0; i < colorsRepeater.count; i++)
            {
                var repItem = colorsRepeater.itemAt(i)
                if (repItem && repItem.colorTool)
                    repItem.colorTool.visible = false
            }
        }

        columns: levelFader.visible ? 2 : 1

        QLCPlusFader
        {
            id: levelFader
            Layout.fillHeight: true
            Layout.rowSpan: 3
            from: 0
            to: 255
            visible: animationObj ? animationObj.visibilityMask & VCAnimation.Fader : true
            value: animationObj ? animationObj.faderLevel : 0
            onValueChanged: if (animationObj) animationObj.faderLevel = value
        }

        Text
        {
            Layout.fillWidth: true
            visible: animationObj ? animationObj.visibilityMask & VCAnimation.Label : true
            font: animationObj ? animationObj.font : Qt.font({ family: UISettings.robotoFontName })
            text: animationObj ? animationObj.caption : ""
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            lineHeight: 0.95
            color: animationRoot.textColor
        }

        RowLayout
        {
            Layout.fillWidth: true
            height: animationRoot.keySize
            spacing: UISettings.radius * 1.5
            Repeater
            {
                id: colorsRepeater
                model: animationObj ? animationObj.colorCount : 0

                delegate: Item
                {
                    required property int index
                    width: animationRoot.keySize
                    height: width
                    visible: animationRoot.colorControlVisible(index)
                    property alias colorTool: picker

                    Rectangle
                    {
                        id: colorButton
                        anchors.fill: parent
                        radius: UISettings.radius * 1.5
                        border.color: colorMouseArea.containsMouse ? "white" : UISettings.bgLighter
                        border.width: 1
                        color: animationObj && animationObj.colors.length > index ? animationObj.colors[index] : "transparent"

                        MouseArea
                        {
                            id: colorMouseArea
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: animationRoot.toggleColorTool(picker, colorButton)
                        }
                    }

                    ColorTool
                    {
                        id: picker
                        parent: animationRoot
                        z: 10000
                        visible: false
                        closeOnSelect: true
                        currentRGB: colorButton.color

                        onToolColorChanged:
                            function(r, g, b, w, a, uv)
                            {
                                if (animationObj)
                                    animationObj.setColorAt(index, Qt.rgba(r, g, b, 1.0))
                            }
                        onClose: visible = false
                    }
                }
            }
        } // RowLayout

        CustomComboBox
        {
            id: algoCombo
            Layout.fillWidth: true
            height: animationRoot.keySize * 0.9
            visible: animationObj ? animationObj.visibilityMask & VCAnimation.PresetCombo : true
            textRole: ""
            model: animationObj ? animationObj.algorithms : null
            currValue: animationObj ? animationObj.algorithmIndex : 0
            onActivated: (index) =>
            {
                if (animationObj)
                    animationObj.algorithmIndex = index
            }
        }

        Flow
        {
            id: presetsFlow
            Layout.fillWidth: true
            Layout.columnSpan: itemsLayout.columns
            spacing: UISettings.radius * 1.5
            visible: animationObj && animationObj.presetsList.length > 0

            Repeater
            {
                id: presetsRepeater
                model: animationObj ? animationObj.presetsList : null

                delegate: Loader
                {
                    required property var modelData
                    sourceComponent: modelData.isKnob ? knobPresetComponent : buttonPresetComponent

                    onLoaded:
                    {
                        item.presetData = modelData
                    }
                }
            }
        }
    }

    Component
    {
        id: buttonPresetComponent

        GenericButton
        {
            property var presetData

            // colour presets are square swatches; named presets share the row width evenly,
            // so they are large enough for a finger
            width: (presetData && presetData.colorIndex >= 0)
                   ? animationRoot.keySize
                   : animationRoot.presetKeyWidth
            height: animationRoot.keySize
            radius: UISettings.radius * 1.5
            label: presetData ? animationRoot.presetButtonLabel(presetData) : ""
            bgColor: (presetData && presetData.colorIndex >= 0 && presetData.color)
                     ? presetData.color : UISettings.bgLight
            // the running preset is marked in the warm accent, like a lit key
            border.color: (presetData && presetData.active) ? UISettings.accent : UISettings.borderSoft
            border.width: (presetData && presetData.active) ? Math.max(3, UISettings.radius * 0.75) : 1

            onClicked:
            {
                if (animationObj && presetData)
                    animationObj.applyPreset(presetData.id)
            }
        }
    }

    Component
    {
        id: knobPresetComponent

        QLCPlusKnob
        {
            id: knobControl
            property var presetData

            width: UISettings.iconSizeDefault
            height: width
            from: 0
            to: 255
            // R/G/B knobs are tinted with their channel color
            knobColor: (presetData && presetData.color) ? presetData.color : "#808080"
            levelColor: (presetData && presetData.color) ? presetData.color : "#00FF00"
            // re-read whenever the matrix colors change (referencing colors makes
            // the binding reactive even though the value comes from a method)
            value: (animationObj && presetData && animationObj.colors)
                   ? animationObj.presetKnobValue(presetData.id) : 0

            onMoved:
            {
                if (animationObj && presetData)
                    animationObj.setPresetKnobValue(presetData.id, value)
            }

            // tooltip indicating the RGB channel this knob controls
            ToolTip.text: knobControl.presetData ? knobControl.presetData.tooltip : ""
            ToolTip.delay: 1000
            ToolTip.timeout: 5000
            ToolTip.visible: knobControl.hovered && ToolTip.text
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
            // attach function here
            if (drag.source.hasOwnProperty("fromFunctionManager"))
                animationObj.functionID = drag.source.itemsList[0]
        }

        states: [
            State
            {
                when: dropArea.containsDrag
                PropertyChanges
                {
                    target: animationRoot
                    color: UISettings.activeDropArea
                }
            }
        ]
    }
}
