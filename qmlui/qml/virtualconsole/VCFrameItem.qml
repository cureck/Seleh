/*
  Q Light Controller Plus
  VCFrameItem.qml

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
    id: frameRoot
    property VCFrame frameObj: null
    property bool dropActive: false
    property bool isSolo: false
    property bool isCollapsed: frameObj ? frameObj.isCollapsed : false

    // Selah: a multi page frame shows its pages as a row of tabs, one tap away,
    // when there is room for them. Otherwise it keeps the arrows and the list
    property real pageTabWidth: UISettings.iconSizeDefault * 2.2
    property bool pageTabs: frameObj ? (frameObj.multiPageMode && !isCollapsed &&
                                        frameObj.pageLabels.length > 1 &&
                                        frameObj.pageLabels.length * pageTabWidth <= width * 0.8) : false

    defaultSurface: UISettings.bgStrong
    color: dropActive ? UISettings.activeDropArea : surfaceColor
    radius: UISettings.radiusLarge
    border.width: 1
    border.color: UISettings.borderSoft
    clip: true

    onFrameObjChanged:
    {
        setCommonProperties(frameObj)
    }

    onIsCollapsedChanged:
    {
        if (isCollapsed)
        {
            frameRoot.width = UISettings.bigItemHeight * 2
            frameRoot.height = UISettings.listItemHeight
        }
        else
        {
            // follow the frame geometry again
            restoreGeometryBindings()
        }
    }

    // Frame header
    Rectangle
    {
        id: frameHeader
        width: parent.width
        // taller when it carries page tabs, so they are finger-sized
        height: frameRoot.pageTabs ? UISettings.iconSizeDefault * 1.2 : UISettings.listItemHeight * 1.15
        color: "transparent"
        visible: frameObj ? frameObj.showHeader : false

        // divider under the header
        Rectangle
        {
            y: parent.height - 1
            width: parent.width
            height: 1
            color: UISettings.borderSoft
        }

        RowLayout
        {
            x: 1
            y: 1
            height: parent.height - 2
            width: parent.width - 2
            spacing: 1

            // expand/collapse button
            IconButton
            {
                width: height
                height: parent.height
                radius: 0
                border.width: 0
                bgColor: "transparent"
                // shown while editing, and on a collapsed frame so it can be opened again:
                // an operator cannot fold a frame away by accident
                visible: isCollapsed || (virtualConsole && virtualConsole.editMode)
                tooltip: qsTr("Expand/Collapse this frame")
                faSource: checked ? FontAwesome.fa_up_right_and_down_left_from_center : FontAwesome.fa_down_left_and_up_right_to_center
                faColor: UISettings.fgMedium
                checkable: true
                checked: isCollapsed
                //checkedColor: bgColor
                onToggled: frameObj.isCollapsed = checked
            }

            // header bar and caption
            Item
            {
                height: parent.height
                // with page tabs the caption takes only the room it needs, and the tabs follow it
                Layout.fillWidth: !frameRoot.pageTabs
                Layout.preferredWidth: frameRoot.pageTabs ? captionText.implicitWidth + UISettings.radius * 5 : -1

                // a solo frame keeps one key lit at a time: marked like a radio button
                Text
                {
                    visible: isSolo
                    x: parent.width - width - UISettings.radius * 2
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    font.family: UISettings.fontAwesomeFontName
                    font.pixelSize: parent.height * 0.36
                    text: FontAwesome.fa_circle_dot
                    color: UISettings.fgMedium
                }
                Text
                {
                    id: captionText
                    x: UISettings.radius * 2
                    width: frameRoot.pageTabs ? implicitWidth : parent.width - x - parent.height
                    height: parent.height
                    font: frameObj ? frameObj.font : Qt.font({ family: UISettings.robotoFontName })
                    text: frameObj ? frameObj.caption : ""
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    color: frameRoot.textColor
                    opacity: 0.85
                }
            }

            // enable button
            IconButton
            {
                width: height
                height: parent.height
                radius: 0
                border.width: 0
                checkable: true
                bgColor: "transparent"
                checkedColor: "transparent"
                tooltip: qsTr("Enable/Disable this frame")
                faSource: checked ? FontAwesome.fa_circle_check : FontAwesome.fa_circle
                faColor: checked ? UISettings.activeDropArea : UISettings.fgMedium
                imgMargins: 1
                checked: frameObj ? !frameObj.isDisabled : true
                visible: frameObj ? frameObj.showEnable : true
                onToggled: if (frameObj) frameObj.isDisabled = !checked
            }

            // Selah: page tabs. The page in view carries the warm mark, like the console page tabs
            Row
            {
                visible: frameRoot.pageTabs
                height: parent.height
                spacing: 0

                Repeater
                {
                    model: frameRoot.pageTabs ? frameObj.pageLabels : null

                    delegate: Item
                    {
                        id: pageTab
                        required property int index
                        required property string modelData
                        property bool isCurrent: frameObj ? frameObj.currentPage === index : false

                        width: Math.max(frameRoot.pageTabWidth, tabLabel.implicitWidth + UISettings.radius * 6)
                        height: parent.height

                        Rectangle
                        {
                            anchors.fill: parent
                            anchors.margins: UISettings.radius * 0.5
                            radius: UISettings.radius
                            color: tabArea.pressed ? UISettings.bgLight
                                                   : (pageTab.isCurrent ? UISettings.bgControl : "transparent")
                        }
                        Text
                        {
                            id: tabLabel
                            anchors.centerIn: parent
                            font.family: frameObj ? frameObj.font.family : UISettings.robotoFontName
                            font.pixelSize: frameObj ? Math.round(frameObj.font.pixelSize * 1.15) : UISettings.textSizeDefault
                            font.bold: true
                            text: pageTab.modelData
                            color: pageTab.isCurrent ? UISettings.fgMain : UISettings.fgMedium
                        }
                        Rectangle
                        {
                            visible: pageTab.isCurrent
                            x: UISettings.radius * 2
                            y: parent.height - height - UISettings.radius * 0.5
                            width: parent.width - UISettings.radius * 4
                            height: Math.max(3, UISettings.radius * 0.6)
                            radius: height / 2
                            color: UISettings.accent
                        }
                        MouseArea
                        {
                            id: tabArea
                            anchors.fill: parent
                            onClicked: if (frameObj) frameObj.currentPage = pageTab.index
                        }
                    }
                }
            }

            // keeps the tabs next to the caption
            Item
            {
                visible: frameRoot.pageTabs
                height: parent.height
                Layout.fillWidth: true
            }

            // multi page controls
            RowLayout
            {
                visible: frameObj ? (frameObj.multiPageMode && !frameRoot.pageTabs) : false
                height: parent.height
                spacing: 2

                IconButton
                {
                    width: height
                    height: parent.height
                    radius: 0
                    border.width: 0
                    bgColor: "transparent"
                    tooltip: qsTr("Previous page")
                    faSource: FontAwesome.fa_angle_left
                    faColor: UISettings.fgMain
                    onClicked: frameObj.gotoPreviousPage()
                }
                CustomComboBox
                {
                    id: pageSelector
                    implicitWidth: Math.max(frameHeader.width * 0.25, UISettings.bigItemHeight)
                    height: parent.height
                    textRole: ""
                    model: frameObj ? frameObj.pageLabels : null
                    currentIndex: frameObj ? frameObj.currentPage : 0
                    onActivated: (index) =>
                    {
                        if (frameObj)
                            frameObj.currentPage = index
                        // binding got  broken, so restore it
                        currentIndex = Qt.binding(function() { return frameObj.currentPage })
                    }
                }
                IconButton
                {
                    x: parent.width - width - 2
                    width: height
                    height: parent.height
                    radius: 0
                    border.width: 0
                    bgColor: "transparent"
                    tooltip: qsTr("Next page")
                    faSource: FontAwesome.fa_angle_right
                    faColor: UISettings.fgMain
                    onClicked: frameObj.gotoNextPage()
                }
            }
        }
    }

    /* This DropArea has a dual usage:
     * 1- it is the parent of the frame chidren
     * 2- it is an actual drop area to drag/drop new or existing widgets
     */
    DropArea
    {
        id: dropArea
        anchors.fill: parent
        objectName: frameObj ? "frameDropArea" + frameObj.id : ""
        z: 5 // children must be above the VCWidget resizeLayer

        onEntered: frameRoot.dropActive = true
        onExited: frameRoot.dropActive = false
        onDropped: (drop) =>
        {
            if (frameObj == null || frameRoot.dropActive === false)
                return

            frameRoot.dropActive = false

            if (drag.source.wObj === frameObj)
            {
                console.log("ERROR: Source and target are the same!!!")
                return
            }

            var pos = drag.source.mapToItem(frameRoot, 0, 0)
            console.log("Item dropped in frame " + frameObj.id + " at pos " + pos)

            //console.log("Drop keys: " + drop.keys)
            if (drop.keys[0] === "vcwidget")
            {
                if (drag.source.widgetType)
                {
                    if (drag.source.widgetType === "buttonmatrix" || drag.source.widgetType === "slidermatrix")
                        virtualConsole.requestAddMatrixPopup(frameObj, dropArea, drag.source.widgetType, pos)
                    else
                        frameObj.addWidget(dropArea, drag.source.widgetType, pos)
                }
                else
                {
                    // reparent the QML item first
                    drag.source.parent = dropArea
                    virtualConsole.moveWidget(drag.source.wObj, frameObj, pos)

                }
            }
            else if (drop.keys[0] === "function")
            {
                frameObj.addFunctions(dropArea, drag.source.itemsList, pos, drag.source.modifiers)
            }
            else if (drop.keys[0] === "pasteWidgets")
            {
                frameObj.addWidgetsFromClipboard(dropArea, virtualConsole.clipboardItemsList(), pos);
            }
        }

        keys: [ "vcwidget", "function", "pasteWidgets" ]
    }

    // disable layer
    Rectangle
    {
        y: frameHeader.height
        width: parent.width
        height: parent.height - y
        z: 5
        visible: frameObj ? frameObj.isDisabled : false
        opacity: 0.55
        color: UISettings.bgStronger
    }
}
