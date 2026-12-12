/*
  Selah
  ServiceSetupPopup.qml

  Modified for Selah (2026): new file.

  The keeper's setup of the service screen: which pages the people at the
  console see, and the PIN that brings up the others.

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
import QtQuick.Controls.Basic

import "."

Popup
{
    id: setupPopup
    objectName: "serviceSetupPopup"
    parent: mainView
    anchors.centerIn: parent
    width: Math.min(mainView.width * 0.8, UISettings.bigItemHeight * 12)
    modal: true
    closePolicy: Popup.NoAutoClose
    padding: UISettings.iconSizeDefault * 0.6

    /* one entry per page: true when the page stays open */
    property var openPages: []
    /* "pick" the pages and the PIN, then the "result" when there is something to say */
    property string stage: "pick"
    property string result: ""

    readonly property int openCount:
    {
        var n = 0
        for (var i = 0; i < openPages.length; i++)
            if (openPages[i]) n++
        return n
    }

    onAboutToShow:
    {
        var list = []
        var any = virtualConsole.lockedPagesCount > 0
        for (var i = 0; i < virtualConsole.pagesCount; i++)
        {
            var page = virtualConsole.page(i)
            // a show without a lock yet: suggest the first page for the people at the console
            list.push(any ? (page && page.PIN === 0) : i === 0)
        }
        openPages = list
        stage = "pick"
        result = ""
        setupPad.clear()
        setupPad.note = ""
    }
    onVisibleChanged: if (typeof mainView !== "undefined" && mainView) mainView.setDimScreen(visible)

    function apply(pin)
    {
        var list = []
        for (var i = 0; i < openPages.length; i++)
            if (openPages[i] || pin === "") list.push(i)
        var said = safetyNet.applyServicePages(list, pin)
        if (said === "")
            said = pin === "" ? qsTr("The lock is off: every page is open again. This is in the show file now.")
                              : qsTr("Done, and in the show file now. Started with the \"Selah Console\" icon, " +
                                     "the console shows the open pages only; the lock key and the PIN bring up the others.")
        result = said
        stage = "result"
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
                Layout.fillWidth: true
                text: qsTr("Service screen")
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 2
                font.bold: true
                color: UISettings.fgMain
            }

            Text
            {
                visible: setupPopup.stage === "pick"
                Layout.fillWidth: true
                text: qsTr("Choose the pages the people at the console see. The other pages go behind the lock key and one PIN. " +
                           "The PIN guards against a slip of the finger; it is not a safe.")
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 1.1
                color: UISettings.fgLight
                wrapMode: Text.Wrap
            }

            RowLayout
            {
                visible: setupPopup.stage === "pick"
                Layout.fillWidth: true
                spacing: UISettings.iconSizeDefault * 0.6

                ColumnLayout
                {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    spacing: UISettings.iconSizeDefault * 0.2

                    Repeater
                    {
                        model: setupPopup.openPages.length
                        Rectangle
                        {
                            id: pageRow
                            objectName: "servicePage" + index
                            Layout.fillWidth: true
                            implicitHeight: UISettings.iconSizeDefault * 1.4
                            radius: UISettings.radius * 1.5
                            readonly property bool stays: setupPopup.openPages[index] === true
                            color: rowArea.pressed ? UISettings.highlightPressed : UISettings.bgControl
                            border.width: 1
                            border.color: stays ? UISettings.accent : UISettings.bgLight

                            Text
                            {
                                anchors.left: parent.left
                                anchors.leftMargin: UISettings.iconSizeDefault * 0.4
                                anchors.verticalCenter: parent.verticalCenter
                                property var page: virtualConsole.page(index)
                                text: page ? page.caption : ""
                                font.family: UISettings.robotoFontName
                                font.pixelSize: UISettings.textSizeDefault * 1.2
                                font.bold: true
                                color: UISettings.fgMain
                            }
                            Text
                            {
                                objectName: "servicePageState" + index
                                anchors.right: parent.right
                                anchors.rightMargin: UISettings.iconSizeDefault * 0.4
                                anchors.verticalCenter: parent.verticalCenter
                                property string label: pageRow.stays ? qsTr("Open") : qsTr("Behind the PIN")
                                text: label
                                font.family: UISettings.robotoFontName
                                font.pixelSize: UISettings.textSizeDefault * 1.1
                                color: pageRow.stays ? UISettings.accent : UISettings.fgMedium
                            }
                            MouseArea
                            {
                                id: rowArea
                                anchors.fill: parent
                                onClicked:
                                {
                                    var list = setupPopup.openPages.slice()
                                    list[index] = !list[index]
                                    setupPopup.openPages = list
                                }
                            }
                        }
                    }
                }

                ColumnLayout
                {
                    Layout.alignment: Qt.AlignTop
                    spacing: UISettings.iconSizeDefault * 0.2

                    Text
                    {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("PIN, four digits")
                        font.family: UISettings.robotoFontName
                        font.pixelSize: UISettings.textSizeDefault * 1.2
                        font.bold: true
                        color: UISettings.fgMain
                    }
                    SelahKeypad
                    {
                        id: setupPad
                        Layout.alignment: Qt.AlignHCenter
                        keySize: UISettings.iconSizeDefault * 1.5
                    }
                }
            }

            Text
            {
                objectName: "serviceSetupResult"
                visible: setupPopup.stage === "result"
                Layout.fillWidth: true
                text: setupPopup.result
                font.family: UISettings.robotoFontName
                font.pixelSize: UISettings.textSizeDefault * 1.25
                color: UISettings.fgLight
                wrapMode: Text.Wrap
            }

            RowLayout
            {
                Layout.fillWidth: true
                spacing: UISettings.iconSizeDefault * 0.4

                SelahKey
                {
                    objectName: "serviceSetupCancel"
                    visible: setupPopup.stage === "pick"
                    label: qsTr("Cancel")
                    onClicked: setupPopup.close()
                }
                SelahKey
                {
                    objectName: "serviceSetupOff"
                    visible: setupPopup.stage === "pick" && virtualConsole.lockedPagesCount > 0
                    label: qsTr("Take the lock off")
                    onClicked: setupPopup.apply("")
                }
                SelahKey
                {
                    objectName: "serviceSetupSet"
                    visible: setupPopup.stage === "pick"
                    primary: true
                    enabled: setupPad.value.length === 4 && setupPopup.openCount > 0 &&
                             setupPopup.openCount < setupPopup.openPages.length
                    label: qsTr("Set the lock")
                    onClicked:
                    {
                        if (setupPad.value.charAt(0) === "0")
                        {
                            setupPad.clear()
                            setupPad.note = qsTr("Not starting with 0")
                            return
                        }
                        setupPopup.apply(setupPad.value)
                    }
                }
                SelahKey
                {
                    objectName: "serviceSetupClose"
                    visible: setupPopup.stage === "result"
                    primary: true
                    label: qsTr("Close")
                    onClicked: setupPopup.close()
                }
            }
        }
}
