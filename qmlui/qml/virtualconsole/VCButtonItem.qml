/*
  Q Light Controller Plus
  VCButtonItem.qml

  Copyright (c) Massimo Callegari

  Modified for Selah (2026): flat key with a lit ring, touch feedback.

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
    id: buttonRoot
    property VCButton buttonObj: null
    property int btnState: buttonObj ? buttonObj.state : VCButton.Inactive
    property int btnAction: buttonObj ? buttonObj.actionType : VCButton.Toggle
    property color activeColor: buttonObj && (buttonObj.flashOverrides || buttonObj.flashForceLTP) ? "#FF6B6B" : UISettings.accent

    // true while a finger or the mouse holds the key down
    property bool isDown: false
    property bool isLit: btnState === VCButton.Active
    property real ringWidth: Math.max(3, screenPixelDensity * UISettings.scalingFactor * 0.9)

    radius: UISettings.radius * 1.5
    border.width: 0
    color: isDown ? Qt.darker(surfaceColor, 1.35) : (isLit ? Qt.lighter(surfaceColor, 1.15) : surfaceColor)
    scale: isDown ? 0.97 : 1.0

    Behavior on scale { NumberAnimation { duration: 70 } }

    function checkActionType()
    {
        if (btnAction === VCButton.Flash)
            buttonIcon.source = "qrc:/flash.svg"
        else if (btnAction === VCButton.StopAll)
            buttonIcon.source = "qrc:/stopall.svg"
        else if (btnAction === VCButton.Blackout)
            buttonIcon.source = "qrc:/blackout.svg"
        else
            buttonIcon.source = ""
    }

    onBtnStateChanged:
    {
        if (btnState === VCButton.Inactive)
        {
            // activate the blink effect here
            blink.start()
        }
    }

    onButtonObjChanged:
    {
        setCommonProperties(buttonObj)
        setBgImageMargins(4)
        checkActionType()
    }

    onBtnActionChanged: checkActionType()

    // hairline edge that lifts an idle key off the surface behind it
    Rectangle
    {
        anchors.fill: parent
        radius: buttonRoot.radius
        color: "transparent"
        border.width: 1
        border.color: Qt.lighter(buttonRoot.surfaceColor, 1.6)
        opacity: 0.55
        visible: btnState === VCButton.Inactive
    }

    // ring: lit while the attached function runs
    Rectangle
    {
        id: activeBorder
        anchors.fill: parent
        radius: buttonRoot.radius
        color: "transparent"
        visible: btnState !== VCButton.Inactive
        border.width: ringWidth
        border.color: activeColor
        opacity: btnState === VCButton.Monitoring ? 0.55 : 1.0

        // dark gap, so the ring reads on a key of any colour
        Rectangle
        {
            anchors.fill: parent
            anchors.margins: ringWidth
            radius: Math.max(0, buttonRoot.radius - ringWidth)
            color: "transparent"
            border.width: Math.max(2, ringWidth * 0.6)
            border.color: Qt.rgba(0, 0, 0, 0.55)
        }
    }

    Item
    {
        id: bodyBg
        anchors.fill: parent
        anchors.margins: ringWidth + 2
        clip: true

        Text
        {
            z: 2
            anchors.fill: parent
            font: buttonObj ? buttonObj.font : Qt.font({ family: UISettings.robotoFontName })
            text: buttonObj ? buttonObj.caption : ""
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            lineHeight: 0.95
            color: buttonRoot.textColor
        }

        Image
        {
            id: buttonIcon
            visible: buttonObj ? (buttonObj.actionType != VCButton.Toggle) : false
            width: Math.max(16, Math.min(parent.width, parent.height) * 0.24)
            height: width
            x: parent.width - width
            z: 1
            opacity: 0.8
            source: ""
            sourceSize: Qt.size(width, height)
        }
    }

    // brief flash that confirms a touch
    Rectangle
    {
        anchors.fill: parent
        radius: buttonRoot.radius
        color: "transparent"

        ColorAnimation on color
        {
            id: blink
            from: Qt.rgba(1, 1, 1, 0.4)
            to: "transparent"
            duration: 260
            running: false
        }
    }

    /* Selah: while Store is armed, a tap on a key that plays a scene asks to
       save the look on stage in it. Returns true when the tap was taken. */
    property bool storeUi: false

    function askStore()
    {
        if (!buttonObj || !buttonObj.storeArmed || !buttonObj.canStore())
            return false

        // Selah: in Practice nothing is stored, and no question is asked about it either
        if (safetyNet.storeBlocked())
            return true

        // Selah: saved at once, with "Saved, Undo" in the tray: no question first
        if (safetyNet.savesAtOnceById(buttonObj.id))
        {
            if (buttonObj.storeFromOutput())
                blink.start()
            return true
        }

        storeUi = true
        storePopup.item.message = qsTr("Save the look on stage in \"%1\"?").arg(buttonObj.caption)
        storePopup.item.open()
        return true
    }

    Loader
    {
        id: storePopup
        active: buttonRoot.storeUi
        sourceComponent:
            CustomPopupDialog
            {
                parent: Overlay.overlay
                width: UISettings.bigItemHeight * 6
                title: qsTr("Store")
                standardButtons: Dialog.Ok | Dialog.Cancel
                onAccepted: if (buttonObj.storeFromOutput()) blink.start()
                onRejected: buttonObj.storeArmed = false
            }
    }

    MouseArea
    {
        anchors.fill: parent
        enabled: buttonObj && !buttonObj.isDisabled

        onClicked:
        {
            if (virtualConsole.editMode)
                return;

            if (buttonRoot.askStore())
                return;

            if (buttonObj.actionType === VCButton.Toggle || buttonObj.actionType === VCButton.Blackout)
            {
                buttonObj.requestStateChange(btnState === VCButton.Active ? false : true)
            }
            else if (buttonObj.actionType !== VCButton.Flash)
            {
                buttonObj.requestStateChange(true)
                blink.start()
            }
        }
        onPressed:
        {
            if (virtualConsole.editMode)
                return;

            buttonRoot.isDown = true
            if (buttonObj.actionType === VCButton.Flash && !buttonObj.storeArmed)
                buttonObj.requestStateChange(true)
        }
        onReleased:
        {
            buttonRoot.isDown = false
            if (virtualConsole.editMode)
                return;

            if (buttonObj.actionType === VCButton.Flash && !buttonObj.storeArmed)
                buttonObj.requestStateChange(false)
        }
        onCanceled: buttonRoot.isDown = false
    }

    MultiPointTouchArea
    {
        anchors.fill: parent
        enabled: buttonObj && !buttonObj.isDisabled
        mouseEnabled: false
        maximumTouchPoints: 1

        onPressed:
        {
            if (virtualConsole.editMode)
                return;

            buttonRoot.isDown = true
            if (buttonObj.actionType === VCButton.Flash && !buttonObj.storeArmed)
                buttonObj.requestStateChange(true)
        }
        onReleased:
        {
            buttonRoot.isDown = false
            if (virtualConsole.editMode)
                return;

            if (buttonRoot.askStore())
                return;

            if (buttonObj.actionType === VCButton.Flash)
                buttonObj.requestStateChange(false)
            else if (buttonObj.actionType === VCButton.Toggle || buttonObj.actionType === VCButton.Blackout)
                buttonObj.requestStateChange(btnState === VCButton.Active ? false : true)
            else
            {
                buttonObj.requestStateChange(true)
                blink.start()
            }
        }
        onCanceled: buttonRoot.isDown = false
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
                buttonObj.functionID = drag.source.itemsList[0]
        }

        states: [
            State
            {
                when: dropArea.containsDrag
                PropertyChanges
                {
                    target: buttonRoot
                    color: UISettings.activeDropArea
                }
            }
        ]
    }
}
