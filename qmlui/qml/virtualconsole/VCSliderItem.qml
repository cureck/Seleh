/*
  Q Light Controller Plus
  VCSliderItem.qml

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

import org.qlcplus.classes 1.0
import "."

VCWidgetItem
{
    id: sliderRoot
    property VCSlider sliderObj: null
    property int sliderValue: sliderObj ? sliderObj.value : 0
    property int sliderMode: sliderObj ? sliderObj.sliderMode : VCSlider.Adjust
    // Selah: a group master is drawn like a submaster
    property bool masterLook: sliderMode === VCSlider.Submaster || sliderMode === VCSlider.GroupMaster
    // Selah: a short slider that carries a colour or preset picker is drawn as one key.
    // There is no room for a fader at that height, and the picker is what the widget is for
    property bool pickerKey: sliderObj ? (sliderObj.clickAndGoType !== VCSlider.CnGNone &&
                                          height < UISettings.iconSizeDefault * 3) : false

    radius: UISettings.radius * 1.5
    onSliderObjChanged: setCommonProperties(sliderObj)

    Gradient
    {
        id: submasterHandleGradient
        GradientStop { position: 0; color: "#5C6675" }
        GradientStop { position: 1.0; color: "#3E4652" }
    }

    Gradient
    {
        id: submasterHandleGradientHover
        GradientStop { position: 0; color: "#75808F" }
        GradientStop { position: 1.0; color: "#525C6B" }
    }

    Gradient
    {
        id: grandMasterHandleGradient
        GradientStop { position: 0; color: "#FF7C7C" }
        GradientStop { position: 1.0; color: "#D94848" }
    }

    Gradient
    {
        id: grandMasterHandleGradientHover
        GradientStop { position: 0; color: "#FF9A9A" }
        GradientStop { position: 1.0; color: "#E86060" }
    }

    Rectangle
    {
        visible: sliderObj && sliderObj.monitorEnabled
        y: slFader.y
        x: parent.width - width
        height: slFader.height
        width: UISettings.listItemHeight * 0.2
        rotation: sliderObj ? (sliderObj.invertedAppearance ? 0 : 180) : 180
        color: UISettings.bgLight
        border.width: 1
        border.color: UISettings.bgStrong

        Rectangle
        {
            x: 1
            y: 1
            color: UISettings.activeDropArea
            height: sliderObj ? parent.height * (sliderObj.monitorValue / 255) : 0
            width: parent.width - 2
        }
    }

    ColumnLayout
    {
        anchors.fill: parent
        anchors.margins: UISettings.radius
        spacing: UISettings.radius
        // value text box
        Text
        {
            visible: !sliderRoot.pickerKey
            Layout.alignment: Qt.AlignHCenter
            height: UISettings.listItemHeight
            font: sliderObj ? sliderObj.font : Qt.font({ family: UISettings.robotoFontName })
            text: sliderObj ? (sliderObj.valueDisplayStyle === VCSlider.DMXValue ?
                               sliderValue : Math.round((sliderValue * 100.0) / 255.0) + "%") : sliderValue
            color: sliderRoot.textColor
        }

        // the central fader
        QLCPlusFader
        {
            id: slFader
            visible: sliderObj ? (sliderObj.widgetStyle === VCSlider.WSlider && !sliderRoot.pickerKey) : false
            enabled: visible && !sliderObj.isDisabled
            Layout.alignment: Qt.AlignHCenter
            Layout.fillHeight: true
            Layout.fillWidth: true
            rotation: sliderObj ? (sliderObj.invertedAppearance ? 180 : 0) : 0
            scaleFactor: sliderObj ? sliderObj.scaleFactor : 1.0
            from: sliderObj ? sliderObj.rangeLowLimit : 0
            to: sliderObj ? sliderObj.rangeHighLimit : 255
            value: sliderValue
            handleGradient: masterLook ? submasterHandleGradient :
                            (sliderMode === VCSlider.GrandMaster ? grandMasterHandleGradient : defaultGradient)
            handleGradientHover: masterLook ? submasterHandleGradientHover :
                                 (sliderMode === VCSlider.GrandMaster ? grandMasterHandleGradientHover : defaultGradientHover)
            trackColor: masterLook ? UISettings.activeDropArea :
                        (sliderMode === VCSlider.GrandMaster ? "#FF6B6B" : defaultTrackColor)
            handleLineColor: masterLook ? UISettings.activeDropArea :
                             (sliderMode === VCSlider.GrandMaster ? "#3A0E0E" : "#14161A")

            // Selah: on the console a fader moves with the finger instead of jumping to it
            followFinger: true
            onFingerMoved: (newValue) => { if (sliderObj) sliderObj.value = newValue }
            onMoved: if (sliderObj) sliderObj.value = valueAt(position)
        }

        QLCPlusKnob
        {
            id: slKnob
            visible: sliderObj ? (sliderObj.widgetStyle === VCSlider.WKnob && !sliderRoot.pickerKey) : false
            enabled: visible && !sliderObj.isDisabled
            Layout.alignment: Qt.AlignHCenter
            Layout.fillHeight: true
            Layout.fillWidth: true
            from: sliderObj ? sliderObj.rangeLowLimit : 0
            to: sliderObj ? sliderObj.rangeHighLimit : 255
            value: sliderValue

            onMoved: if (sliderObj) sliderObj.value = value
        }

        // widget name text box
        Text
        {
            id: sliderText
            //width: sliderRoot.width
            visible: !sliderRoot.pickerKey
            Layout.fillWidth: true
            height: UISettings.listItemHeight
            font: sliderObj ? sliderObj.font : Qt.font({ family: UISettings.robotoFontName })
            text: sliderObj ? sliderObj.caption : ""
            color: sliderRoot.textColor
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap

            function calculateTextHeight()
            {
                sliderText.wrapMode = Text.NoWrap
                var ratio = Math.ceil(sliderText.paintedWidth / width)
                if (ratio == 0)
                    return

                height = ratio * font.pixelSize
                if (ratio > 1)
                    sliderText.wrapMode = Text.Wrap
            }

            Component.onCompleted: calculateTextHeight()
            onWidthChanged: calculateTextHeight()
            onFontChanged: calculateTextHeight()
            onTextChanged: calculateTextHeight()
        }

        // Override reset button
        IconButton
        {
            visible: sliderObj ? sliderObj.monitorEnabled : false
            Layout.alignment: Qt.AlignHCenter
            faSource: FontAwesome.fa_xmark
            faColor: UISettings.fgLight
            bgColor: sliderObj && sliderObj.isOverriding ? "#D94848" : UISettings.bgLight
            enabled: sliderObj ? !sliderObj.isDisabled : true
            onClicked: if (sliderObj) sliderObj.isOverriding = false
        }

        IconButton
        {
            visible: sliderObj ? sliderObj.adjustFlashEnabled : false
            Layout.alignment: Qt.AlignHCenter
            faSource: FontAwesome.fa_star
            faColor: "deepskyblue"
            tooltip: qsTr("Flash the controlled Function")
            enabled: sliderObj ? !sliderObj.isDisabled : true
            onPressed:
            {
                if (sliderObj)
                    sliderObj.flashFunction(true)
            }
            onReleased:
            {
                if (sliderObj)
                    sliderObj.flashFunction(false)
            }
        }

        // Click & Go button
        IconButton
        {
            id: clickAndGoButton
            visible: cngType
            enabled: sliderObj ? !sliderObj.isDisabled : true
            width: UISettings.iconSizeDefault * 1.2
            height: sliderRoot.pickerKey ? UISettings.iconSizeDefault * 0.5 : width
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: sliderRoot.pickerKey
            Layout.fillHeight: sliderRoot.pickerKey
            bgColor: sliderRoot.pickerKey ? UISettings.bgLight : UISettings.bgControl

            // as a key, the colour in use is a bar along the bottom edge and the name sits above it
            property real swatchMargin: 5
            property real swatchBar: Math.max(6, Math.round(height * 0.16))
            property real swatchY: sliderRoot.pickerKey ? height - swatchMargin - swatchBar : swatchMargin
            property real swatchHeight: sliderRoot.pickerKey ? swatchBar : height - swatchMargin * 2

            property int cngType: sliderObj ? sliderObj.clickAndGoType : VCSlider.CnGNone
            property string cngResource: sliderObj ? sliderObj.cngPresetResource : ""

            onCngTypeChanged:
            {
                switch(cngType)
                {
                    case VCSlider.CnGNone: colorToolLoader.source = ""; break;
                    case VCSlider.CnGColors: colorToolLoader.source = "qrc:/ColorTool.qml"; break;
                    case VCSlider.CnGPreset: colorToolLoader.source = "qrc:/PresetsTool.qml"; break;
                }
            }

            onCngResourceChanged:
            {
                if (cngResource === "")
                {
                    colorPreviewBox.biColor = false
                    presetPreviewBox.visible = false
                    presetImageBox.source = ""
                    return
                }

                presetPreviewBox.visible = true
                if (Qt.platform.os === "android")
                    presetImageBox.source = cngResource
                else
                    presetImageBox.source = "file:" + cngResource
            }

            onClicked: colorToolLoader.toggleVisibility()

            // the tool is reparented to the page, so hide it explicitly
            onEnabledChanged:
            {
                if (!enabled && colorToolLoader.item)
                    colorToolLoader.item.visible = false
            }

            MultiColorBox
            {
                id: colorPreviewBox
                x: clickAndGoButton.swatchMargin
                y: clickAndGoButton.swatchY
                width: parent.width - clickAndGoButton.swatchMargin * 2
                height: clickAndGoButton.swatchHeight
                primary: sliderObj ? sliderObj.cngPrimaryColor : "black"
                secondary: sliderObj ? sliderObj.cngSecondaryColor : "black"

                onSecondaryChanged:
                {
                    if (clickAndGoButton.cngType == VCSlider.CnGPreset && secondary != "#000000")
                        biColor = true
                    else
                        biColor = false
                }
            }

            Rectangle
            {
                id: presetPreviewBox
                visible: false
                x: clickAndGoButton.swatchMargin
                y: clickAndGoButton.swatchY
                width: parent.width - clickAndGoButton.swatchMargin * 2
                height: clickAndGoButton.swatchHeight

                Image
                {
                    id: presetImageBox
                    anchors.fill: parent
                }
            }

            Text
            {
                visible: sliderRoot.pickerKey
                x: clickAndGoButton.swatchMargin
                y: 0
                width: parent.width - clickAndGoButton.swatchMargin * 2
                height: clickAndGoButton.swatchY
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                font: sliderObj ? sliderObj.font : Qt.font({ family: UISettings.robotoFontName })
                text: sliderObj ? sliderObj.caption : ""
                color: UISettings.fgMain
            }

            Loader
            {
                id: colorToolLoader

                function toggleVisibility()
                {
                    if (!item)
                        return

                    item.visible = !item.visible
                    if (!item.visible)
                        return

                    if (sliderObj && clickAndGoButton.cngType == VCSlider.CnGPreset)
                        item.updatePresets(sliderObj.clickAndGoPresetsList)

                    item.parent = virtualConsole.currentPageItem()
                    var pageItem = item.parent
                    if (!pageItem)
                        return

                    var posInPage = clickAndGoButton.mapToItem(pageItem, 0, clickAndGoButton.height)
                    var toolWidth = Math.max(item.width, item.implicitWidth)
                    var toolHeight = Math.max(item.height, item.implicitHeight)
                    var belowY = posInPage.y
                    var aboveY = posInPage.y - clickAndGoButton.height - toolHeight
                    var preferredY = (belowY + toolHeight <= pageItem.height) ? belowY : aboveY

                    item.x = Math.max(0, Math.min(posInPage.x, pageItem.width - toolWidth))
                    item.y = Math.max(0, Math.min(preferredY, pageItem.height - toolHeight))
                }

                onLoaded:
                {
                    item.visible = false
                    item.closeOnSelect = true
                    if (sliderObj && clickAndGoButton.cngType == VCSlider.CnGPreset)
                    {
                        item.rangeLowLimit = sliderObj.rangeLowLimit
                        item.rangeHighLimit = sliderObj.rangeHighLimit
                    }
                }

                Connections
                {
                    ignoreUnknownSignals: true
                    target: colorToolLoader.item
                    function onToolColorChanged(r, g, b, w, a, uv)
                    {
                        if (sliderObj)
                            sliderObj.setClickAndGoColors(Qt.rgba(r, g, b, 1.0), Qt.rgba(w, a, uv, 1.0))
                    }
                    function onPresetSelected(cap, fxID, chIdx, value)
                    {
                        if (sliderObj)
                            sliderObj.setClickAndGoPresetValue(value)
                    }
                    function onClose()
                    {
                        target.visible = false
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
            // attach function here
            if (drag.source.hasOwnProperty("fromFunctionManager"))
                sliderObj.controlledFunction = drag.source.itemsList[0]
        }

        states: [
            State
            {
                when: dropArea.containsDrag
                PropertyChanges
                {
                    target: sliderRoot
                    color: UISettings.activeDropArea
                }
            }
        ]
    }
}
