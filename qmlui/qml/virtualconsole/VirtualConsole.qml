/*
  Q Light Controller Plus
  VirtualConsole.qml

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

Rectangle
{
    id: vcContainer
    anchors.fill: parent
    color: "transparent"
    objectName: "virtualConsole"

    property string contextName: "VC"
    property int selectedPage: virtualConsole.selectedPage
    property bool docLoaded: qlcplus.docLoaded

    Component.onCompleted: virtualConsole.editMode = false

    onDocLoadedChanged:
    {
        // force a reload of the selected page
        virtualConsole.selectedPage = 0
        pageLoader.active = false
        pageLoader.active = true
    }

    onSelectedPageChanged:
    {
        pageLoader.source = ""
        if (selectedPage < 0)
            return;
        pageLoader.source = "qrc:/VCPageArea.qml"
    }

    function enableContext(ctx, setChecked)
    {
        console.log("VC enable context " + ctx)

        for (var i = 0; i < pagesRepeater.count; i++)
        {
            console.log("Item " + i + " name: " + pagesRepeater.itemAt(i).contextName)
            if (pagesRepeater.itemAt(i).contextName === ctx)
            {
                pagesRepeater.itemAt(i).visible = true
                // Selah: a page that comes back from its own window is drawn again
                if (i === virtualConsole.selectedPage)
                {
                    pageLoader.active = false
                    pageLoader.active = true
                }
            }
        }
    }

    /** Selah: put the highlight back on the tab of the page in view
     *  (after a PIN was cancelled or refused) */
    /* Selah: the service screen. A console-only start of a show in which pages carry a PIN
       shows the open pages only; the lock key and the PIN bring up the rest */
    readonly property bool serviceMode: qlcplus.accessMask === App.AC_VCControl && lockRev >= 0 &&
                                        virtualConsole.lockedPagesCount > 0
    readonly property bool consoleUnlocked: lockRev >= 0 && virtualConsole.unlocked
    property int lockRev: 0

    /* Selah: the stage map. In the service screen it is one of the keeper's things,
       unless the map of the show says that everyone may open it */
    property bool mapOpen: false
    readonly property bool mapAllowed: stageMap.available && !virtualConsole.editMode &&
                                       (!serviceMode || stageMap.openToAll || consoleUnlocked)
    onMapAllowedChanged: if (!mapAllowed) mapOpen = false

    /* Selah: ask the console. mapAsk shows the stage map only to ask about a light:
       nothing can be changed on it then, so it is open to everyone */
    property bool mapAsk: false
    onMapOpenChanged: if (mapOpen) mapAsk = false

    Connections
    {
        target: virtualConsole
        function onLocksChanged()
        {
            vcContainer.lockRev++
            vcContainer.leaveLockedPage()
        }
        function onPagesCountChanged() { vcContainer.leaveLockedPage() }
    }

    /* never sit on a page whose tab is hidden */
    function leaveLockedPage()
    {
        if (!serviceMode || virtualConsole.pageOpen(virtualConsole.selectedPage))
            return
        for (var i = 0; i < virtualConsole.pagesCount; i++)
        {
            if (virtualConsole.pageOpen(i))
            {
                virtualConsole.selectedPage = i
                break
            }
        }
    }

    /* left open and untouched for a quarter of an hour, the console locks itself again */
    Timer
    {
        id: autoLock
        interval: 15 * 60 * 1000
        running: vcContainer.serviceMode && vcContainer.consoleUnlocked
        onTriggered: virtualConsole.lock()
    }

    Connections
    {
        target: safetyNet
        function onTouched() { if (autoLock.running) autoLock.restart() }
    }

    Popup
    {
        id: lockPopup
        objectName: "lockPopup"
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        closePolicy: Popup.CloseOnEscape
        padding: UISettings.iconSizeDefault * 0.6

        /* three wrong tries and the pad closes: a hand resting on the glass does not get in */
        property int wrongTries: 0

        onOpened:
        {
            wrongTries = 0
            lockPad.clear()
            lockPad.note = ""
            lockPad.forceActiveFocus()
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
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("PIN for the other pages")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.5
                    font.bold: true
                    color: UISettings.fgMain
                }

                SelahKeypad
                {
                    id: lockPad
                    Layout.alignment: Qt.AlignHCenter
                    onCompleted: (value) =>
                    {
                        if (virtualConsole.unlock(value))
                        {
                            lockPopup.close()
                        }
                        else
                        {
                            lockPad.clear()
                            lockPad.note = qsTr("That is not the PIN")
                            if (++lockPopup.wrongTries >= 3)
                                lockPopup.close()
                        }
                    }
                }

                SelahKey
                {
                    objectName: "lockCancel"
                    implicitHeight: UISettings.iconSizeDefault * 1.4
                    label: qsTr("Cancel")
                    onClicked: lockPopup.close()
                }
            }
    }

    function restoreTabSelection()
    {
        var current = pagesRepeater.itemAt(virtualConsole.selectedPage)
        if (current)
            current.checked = true
    }

    function activatePage(pageIndex)
    {
        var pageItem = pagesRepeater.itemAt(pageIndex)
        pageItem.click()
    }

    function requestMatrixPopup(target, mparent, type, pos)
    {
        addMatrixPopup.targetFrame = target
        addMatrixPopup.matrixParent = mparent
        addMatrixPopup.wType = type
        addMatrixPopup.wPos = pos
        addMatrixPopup.open()
    }

    VCRightPanel
    {
        id: rightSidePanel
        visible: qlcplus.accessMask & App.AC_VCEditing
        x: parent.width - width
        z: 5
        height: parent.height
    }

    Rectangle
    {
        id: centerView
        width: parent.width - ((qlcplus.accessMask & App.AC_VCEditing) ? rightSidePanel.width : 0)
        height: parent.height
        color: "transparent"
        clip: true

        Rectangle
        {
            id: vcToolbar
            width: parent.width
            height: UISettings.iconSizeDefault * 1.1 // Selah: taller page tabs for touch
            z: 10
            gradient: Gradient
            {
                id: vcTbGradient
                GradientStop { position: 0; color: UISettings.toolbarStartSub }
                GradientStop { position: 1; color: UISettings.toolbarEnd }
            }

            RowLayout
            {
                id: rowLayout1
                anchors.fill: parent
                spacing: 5
                ButtonGroup { id: vcToolbarGroup }

                // Selah: the tabs sit in a plain Row of their own. The number of pages
                // changes when a show loads, and tabs that come and go directly inside
                // the layout crashed it on the next resize
                Row
                {
                    id: tabsRow
                    Layout.preferredHeight: vcToolbar.height
                    height: vcToolbar.height
                    spacing: 5

                Repeater
                {
                    id: pagesRepeater
                    model: virtualConsole.pagesCount
                    delegate:
                        MenuBarEntry
                        {
                            property VCWidget wObj: virtualConsole.page(index)
                            property string contextName: "PAGE-" + index

                            implicitHeight: vcToolbar.height

                            // Selah: in a console-only start the tab of a page that carries a PIN
                            // stays hidden until the lock key has opened it
                            visible: !vcContainer.serviceMode || (vcContainer.lockRev >= 0 && virtualConsole.pageOpen(index))

                            entryText: wObj ? wObj.caption : qsTr("Page " + index)
                            mFontSize: UISettings.textSizeDefault
                            //editable: true
                            checked: index === virtualConsole.selectedPage ? true : false
                            checkedColor: UISettings.toolbarSelectionSub
                            bgGradient: vcTbGradient
                            ButtonGroup.group: vcToolbarGroup

                            // Selah: a touch on a tab, also the one of the page in view, puts the stage map away
                            onClicked: { vcContainer.mapOpen = false; vcContainer.mapAsk = false }

                            onCheckedChanged:
                            {
                                if (wObj && checked === true)
                                {
                                    // Selah: the highlight coming back to the page in view asks nothing
                                    if (index === virtualConsole.selectedPage)
                                        return
                                    if (wObj.requirePIN())
                                        pinRequestPopup.open()
                                    else
                                        virtualConsole.selectedPage = index
                                }
                            }
                            onRightClicked:
                            {
                                // Selah: a console-only start keeps its pages in the main window,
                                // and a locked page does not open in a window of its own
                                if (qlcplus.accessMask === App.AC_VCControl)
                                    return
                                if (wObj && wObj.requirePIN())
                                    return
                                visible = false
                                contextManager.detachContext("PAGE-" + index)
                            }
                            onTextChanged:
                            {
                                if (wObj)
                                    wObj.caption = text
                            }

                            PopupPINRequest
                            {
                                id: pinRequestPopup
                                onAccepted:
                                {
                                    if (virtualConsole.validatePagePIN(index, currentPIN, sessionValidate) === true)
                                    {
                                        virtualConsole.selectedPage = index
                                    }
                                    else
                                    {
                                        // Selah: a wrong PIN leaves the page in view where it was
                                        // (it used to blank the console, and two crashes followed from that)
                                        pinErrorPopup.open()
                                        vcContainer.restoreTabSelection()
                                    }
                                }
                                onRejected: vcContainer.restoreTabSelection()
                            }

                            CustomPopupDialog
                            {
                                id: pinErrorPopup
                                title: qsTr("Error")
                                message: qsTr("Invalid PIN entered")
                            }
                        }
                }
                } // tabsRow

                // filler
                Rectangle { Layout.fillWidth: true }

                // Selah: the status line. Are the lights patched to an output, is the
                // link to the wall there, is the show saved
                Row
                {
                    id: statusLine
                    objectName: "statusLine"
                    Layout.alignment: Qt.AlignVCenter
                    Layout.rightMargin: 6
                    spacing: 6

                    // a newer build is out: said to the keeper of the console only
                    Rectangle
                    {
                        objectName: "buildNoticePill"
                        visible: buildNotice.available && (qlcplus.accessMask & App.AC_VCEditing)
                        height: vcToolbar.height * 0.62
                        width: buildPillText.implicitWidth + height
                        radius: height / 2
                        color: UISettings.accent

                        Text
                        {
                            id: buildPillText
                            anchors.centerIn: parent
                            text: qsTr("New build ready")
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 0.8
                            font.bold: true
                            color: UISettings.fgOnAccent
                        }

                        MouseArea
                        {
                            anchors.fill: parent
                            onClicked: mainView.openBuildNotice()
                        }
                    }

                    Repeater
                    {
                        model: selahStatus.items
                        delegate:
                            Rectangle
                            {
                                height: vcToolbar.height * 0.62
                                width: statusText.implicitWidth + height * 1.1
                                radius: height / 2
                                color: UISettings.bgControl
                                border.width: 1
                                border.color: modelData.ok ? UISettings.borderSoft : UISettings.accent

                                // the state is in the words; the dot only repeats it
                                Rectangle
                                {
                                    x: parent.height * 0.3
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: parent.height * 0.3
                                    height: width
                                    radius: width / 2
                                    color: !modelData.ok || modelData.changed ? UISettings.accent : UISettings.activeDropArea
                                }

                                Text
                                {
                                    id: statusText
                                    x: parent.height * 0.8
                                    anchors.verticalCenter: parent.verticalCenter
                                    property string label: modelData.label + ": " + modelData.detail
                                    text: label
                                    font.family: UISettings.robotoFontName
                                    font.pixelSize: UISettings.textSizeDefault * 0.8
                                    color: modelData.ok ? UISettings.fgLight : UISettings.fgMain
                                }
                            }
                    }
                }

                IconButton
                {
                    width: vcToolbar.height
                    height: width
                    visible: qlcplus.accessMask & App.AC_VCEditing
                    imgSource: "qrc:/grid.svg"
                    tooltip: qsTr("Enable/Disable widgets snapping")
                    checkable: true
                    checked: virtualConsole.snapping
                    onToggled: virtualConsole.snapping = checked
                }

                // Selah: ask the console
                Rectangle
                {
                    id: askKey
                    objectName: "askKey"
                    visible: !virtualConsole.editMode
                    Layout.alignment: Qt.AlignVCenter
                    Layout.rightMargin: 6
                    Layout.preferredHeight: vcToolbar.height * 0.8
                    Layout.preferredWidth: vcToolbar.height * 0.8
                    radius: height / 2
                    color: askArea.pressed ? UISettings.highlightPressed : UISettings.bgControl
                    border.width: 1
                    border.color: askLayer.pointing || vcContainer.mapAsk ? UISettings.accent : UISettings.bgLight

                    Text
                    {
                        anchors.centerIn: parent
                        text: "?"
                        font.family: UISettings.robotoFontName
                        font.pixelSize: UISettings.textSizeDefault * 1.1
                        font.bold: true
                        color: UISettings.fgLight
                    }
                    MouseArea
                    {
                        id: askArea
                        anchors.fill: parent
                        onClicked: askLayer.openMenu()
                    }
                }

                // Selah: the stage map, the rig seen from above. In the service screen it is
                // behind the lock unless the map of the show says it is open to all
                Rectangle
                {
                    id: stageMapKey
                    objectName: "stageMapKey"
                    visible: vcContainer.mapAllowed
                    Layout.alignment: Qt.AlignVCenter
                    Layout.rightMargin: 6
                    Layout.preferredHeight: vcToolbar.height * 0.8
                    Layout.preferredWidth: stageMapText.implicitWidth + vcToolbar.height * 0.72
                    radius: height / 2
                    color: stageMapArea.pressed ? UISettings.highlightPressed
                                                : (vcContainer.mapOpen ? UISettings.accent : UISettings.bgControl)
                    border.width: 1
                    border.color: vcContainer.mapOpen || stageMap.takenCount > 0 ? UISettings.accent : UISettings.bgLight

                    Text
                    {
                        id: stageMapText
                        anchors.centerIn: parent
                        property string label: vcContainer.mapOpen ? qsTr("Close the map")
                                               : (stageMap.takenCount > 0 ? qsTr("Stage map (%1)").arg(stageMap.takenCount) : qsTr("Stage map"))
                        text: label
                        font.family: UISettings.robotoFontName
                        font.pixelSize: UISettings.textSizeDefault * 0.85
                        font.bold: true
                        color: vcContainer.mapOpen && !stageMapArea.pressed ? UISettings.fgOnAccent : UISettings.fgLight
                    }
                    MouseArea
                    {
                        id: stageMapArea
                        anchors.fill: parent
                        onClicked: vcContainer.mapOpen = !vcContainer.mapOpen
                    }
                }

                // Selah: the lock key of the service screen. Locked, it asks for the PIN
                // that opens the keeper's pages; open, one touch locks them again
                Rectangle
                {
                    id: lockKey
                    objectName: "lockKey"
                    visible: vcContainer.serviceMode
                    Layout.alignment: Qt.AlignVCenter
                    Layout.rightMargin: 6
                    Layout.preferredHeight: vcToolbar.height * 0.8
                    Layout.preferredWidth: lockRow.implicitWidth + vcToolbar.height * 0.64
                    radius: height / 2
                    color: lockArea.pressed ? UISettings.highlightPressed : UISettings.bgControl
                    border.width: 1
                    border.color: vcContainer.consoleUnlocked ? UISettings.accent : UISettings.bgLight

                    Row
                    {
                        id: lockRow
                        anchors.centerIn: parent
                        spacing: 6

                        Text
                        {
                            anchors.verticalCenter: parent.verticalCenter
                            text: vcContainer.consoleUnlocked ? FontAwesome.fa_lock_open : FontAwesome.fa_lock
                            font.family: UISettings.fontAwesomeFontName
                            font.pixelSize: UISettings.textSizeDefault * 0.85
                            color: vcContainer.consoleUnlocked ? UISettings.accent : UISettings.fgLight
                        }
                        Text
                        {
                            id: lockText
                            anchors.verticalCenter: parent.verticalCenter
                            property string label: vcContainer.consoleUnlocked ? qsTr("Lock") : qsTr("Locked")
                            text: label
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 0.85
                            font.bold: true
                            color: vcContainer.consoleUnlocked ? UISettings.accent : UISettings.fgLight
                        }
                    }

                    MouseArea
                    {
                        id: lockArea
                        anchors.fill: parent
                        onClicked:
                        {
                            if (vcContainer.consoleUnlocked)
                                virtualConsole.lock()
                            else
                                lockPopup.open()
                        }
                    }
                }

                ZoomItem
                {
                    // Selah: the zoom keys belong to the keeper of the console
                    visible: (qlcplus.accessMask & App.AC_VCEditing) !== 0
                    width: UISettings.iconSizeMedium * 2
                    implicitHeight: vcToolbar.height - 2
                    fontColor: UISettings.fgLight
                    onZoomOutClicked: { virtualConsole.setPageScale(-0.1) }
                    onZoomInClicked: { virtualConsole.setPageScale(0.1) }
                }
            }

        }
        // Selah: what the console is doing differently right now, said across the full width:
        // Practice (the lights are held), and the two ways of asking
        Column
        {
            id: consoleBanners
            anchors.top: vcToolbar.bottom
            width: centerView.width
            z: 8

            Rectangle
            {
                id: practiceBanner
                objectName: "practiceBanner"
                visible: safetyNet.practice
                width: parent.width
                height: visible ? UISettings.iconSizeDefault * 1.5 : 0
                color: UISettings.accent

                Text
                {
                    anchors.left: parent.left
                    anchors.leftMargin: UISettings.iconSizeDefault * 0.4
                    anchors.right: practiceEndKey.left
                    anchors.rightMargin: UISettings.iconSizeDefault * 0.3
                    anchors.verticalCenter: parent.verticalCenter
                    property string label: safetyNet.practiceEnding
                        ? qsTr("Ending practice: the console is going back to where it was. The lights are still held.")
                        : qsTr("Practice. The lights are held as they were. Nothing you touch reaches the stage, and nothing is stored.")
                    text: label
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.15
                    font.bold: true
                    color: UISettings.fgOnAccent
                    elide: Text.ElideRight
                }
                Rectangle
                {
                    id: practiceEndKey
                    objectName: "practiceEndKey"
                    visible: !safetyNet.practiceEnding
                    anchors.right: parent.right
                    anchors.rightMargin: UISettings.iconSizeDefault * 0.3
                    anchors.verticalCenter: parent.verticalCenter
                    height: parent.height * 0.76
                    width: practiceEndText.implicitWidth + height
                    radius: UISettings.radius * 1.5
                    color: practiceEndArea.pressed ? UISettings.highlightPressed : UISettings.bgStrong

                    Text
                    {
                        id: practiceEndText
                        anchors.centerIn: parent
                        property string label: qsTr("End practice")
                        text: label
                        font.family: UISettings.robotoFontName
                        font.pixelSize: UISettings.textSizeDefault * 1.1
                        font.bold: true
                        color: UISettings.fgMain
                    }
                    MouseArea
                    {
                        id: practiceEndArea
                        anchors.fill: parent
                        onClicked: safetyNet.endPractice()
                    }
                }
            }

            Rectangle
            {
                id: askBanner
                objectName: "askBanner"
                visible: askLayer.pointing || vcContainer.mapAsk
                width: parent.width
                height: visible ? UISettings.iconSizeDefault * 1.5 : 0
                color: UISettings.highlight

                Text
                {
                    anchors.left: parent.left
                    anchors.leftMargin: UISettings.iconSizeDefault * 0.4
                    anchors.right: askDoneKey.left
                    anchors.rightMargin: UISettings.iconSizeDefault * 0.3
                    anchors.verticalCenter: parent.verticalCenter
                    property string label: vcContainer.mapAsk
                        ? qsTr("Why is that light on? Touch a light on the map to read what holds it.")
                        : qsTr("What does this do? Touch a key, a fader or a list to read what it does. It will not be operated.")
                    text: label
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.15
                    font.bold: true
                    color: "#FFFFFF"
                    elide: Text.ElideRight
                }
                Rectangle
                {
                    id: askDoneKey
                    objectName: "askDoneKey"
                    anchors.right: parent.right
                    anchors.rightMargin: UISettings.iconSizeDefault * 0.3
                    anchors.verticalCenter: parent.verticalCenter
                    height: parent.height * 0.76
                    width: askDoneText.implicitWidth + height
                    radius: UISettings.radius * 1.5
                    color: askDoneArea.pressed ? UISettings.highlightPressed : UISettings.bgStrong

                    Text
                    {
                        id: askDoneText
                        anchors.centerIn: parent
                        property string label: qsTr("Done asking")
                        text: label
                        font.family: UISettings.robotoFontName
                        font.pixelSize: UISettings.textSizeDefault * 1.1
                        font.bold: true
                        color: UISettings.fgMain
                    }
                    MouseArea
                    {
                        id: askDoneArea
                        anchors.fill: parent
                        onClicked:
                        {
                            askLayer.pointing = false
                            vcContainer.mapAsk = false
                        }
                    }
                }
            }
        }

        Loader
        {
            id: pageLoader
            z: 0
            anchors.top: consoleBanners.bottom
            width: centerView.width
            // Selah: the tray keeps its strip at the bottom at all times, so nothing jumps when it fills
            height: parent.height - vcToolbar.height - consoleBanners.height - takeOverTray.height
            source: "qrc:/VCPageArea.qml"

            onLoaded:
            {
                // set the page
                pageLoader.item.page = selectedPage
            }
        }

        // Selah: the stage map lies over the page while it is open; the tabs and the tray stay
        Loader
        {
            id: stageMapLoader
            z: 5
            anchors.top: consoleBanners.bottom
            width: centerView.width
            height: pageLoader.height
            active: vcContainer.mapOpen || vcContainer.mapAsk
            source: "qrc:/StageMapView.qml"
            onLoaded: item.askMode = Qt.binding(function() { return vcContainer.mapAsk })
        }

        Connections
        {
            target: stageMapLoader.item
            ignoreUnknownSignals: true
            function onAsked(answer) { askLayer.showAnswer(answer) }
        }

        // Selah: ask the console (the menu behind the ? key, and the layer that turns a touch into a question)
        AskLayer
        {
            id: askLayer
            z: 7
            anchors.top: consoleBanners.bottom
            width: centerView.width
            height: pageLoader.height
            pageItem: pageLoader.item
            onWhyRequested:
            {
                pointing = false
                vcContainer.mapOpen = false
                vcContainer.mapAsk = true
            }
            onPointingChanged: if (pointing) { vcContainer.mapOpen = false; vcContainer.mapAsk = false }
        }

        // Selah: what is taken over from the cue, Undo and Release all
        TakeOverTray
        {
            id: takeOverTray
            anchors.bottom: parent.bottom
            width: centerView.width
            z: 9
        }
    }


    CustomPopupDialog
    {
        id: addMatrixPopup
        z: 99

        property var matrixParent: null
        property VCFrame targetFrame: null
        property string wType: ""
        property point wPos

        title: qsTr("Widget matrix setup")

        contentItem:
            GridLayout
            {
                width: parent.width
                height: UISettings.iconSizeDefault * rows
                columns: 4
                rowSpacing: 5
                columnSpacing: 5

                // row 1
                RobotoText  { label: qsTr("Columns") }
                CustomSpinBox
                {
                    id: mxColumns
                    from: 1
                    to: 99
                    value: 5
                }

                RobotoText  { label: qsTr("Rows") }
                CustomSpinBox
                {
                    id: mxRows
                    from: 1
                    to: 99
                }

                // row 2
                RobotoText  { label: qsTr("Width") }
                CustomSpinBox
                {
                    id: wWidth
                    from: 1
                    to: 999
                    suffix: "px"
                    value: addMatrixPopup.wType === "buttonmatrix" ? screenPixelDensity * 17 : screenPixelDensity * 15
                }

                RobotoText  { label: qsTr("Height") }
                CustomSpinBox
                {
                    id: wHeight
                    from: 1
                    to: 999
                    suffix: "px"
                    value: addMatrixPopup.wType === "buttonmatrix" ? screenPixelDensity * 17 : screenPixelDensity * 40
                }

                // row 3
                Row
                {
                    Layout.columnSpan: 4
                    Layout.fillWidth: true
                    spacing: 10

                    RobotoText  { label: qsTr("Frame type") }
                    CustomCheckBox
                    {
                        id: normalFrameCheck
                        height: UISettings.iconSizeMedium
                        width: height
                        checked: true
                        autoExclusive: true
                    }
                    RobotoText  { label: qsTr("Normal") }
                    CustomCheckBox
                    {
                        id: soloFrameCheck
                        height: UISettings.iconSizeMedium
                        width: height
                        autoExclusive: true
                    }
                    RobotoText  { label: qsTr("Solo") }
                }
            }

        onAccepted: targetFrame.addWidgetMatrix(matrixParent, wType, wPos, Qt.size(mxColumns.value, mxRows.value),
                                                Qt.size(wWidth.value, wHeight.value), soloFrameCheck.checked)
    }
}
