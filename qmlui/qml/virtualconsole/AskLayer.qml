/*
  Selah
  AskLayer.qml

  Modified for Selah (2026): new file.

  Ask the console: the menu behind the ? key, the layer that catches a touch
  while "What does this do?" is on, the answers, the guides and the question
  before Practice starts.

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

Item
{
    id: ask

    /** The page area underneath: it knows which control lies under a point */
    property Item pageItem: null
    /** "What does this do?" is on: the next touches are questions, not commands */
    property bool pointing: false

    /** The person wants to ask about a light: the stage map is to open for that */
    signal whyRequested()

    function openMenu()
    {
        menu.open()
    }

    function showAnswer(answer)
    {
        if (answer === undefined || answer.title === undefined)
            return
        answerPopup.answer = answer
        answerPopup.open()
    }

    readonly property real gap: UISettings.iconSizeDefault * 0.3

    /* ---------------- "What does this do?": a touch is a question ---------------- */
    MouseArea
    {
        objectName: "askPointer"
        anchors.fill: parent
        enabled: ask.pointing
        visible: ask.pointing
        onClicked: (mouse) =>
        {
            var id = ask.pageItem ? ask.pageItem.widgetAt(mouse.x, mouse.y) : -1
            if (id >= 0)
                ask.showAnswer(askConsole.describeWidget(id))
        }
    }

    /* The lists in these popups change while the show loads and while they are in use. They are
       laid out by plain columns: a Repeater that rebuilds its items inside a Layout can leave the
       layout holding an item that is gone */

    /* closing the list takes its keys away, the one that was touched included: the rest happens here */
    function openGuide(guide)
    {
        guideCard.guide = guide
        guideCard.open()
        guideList.close()
    }

    function entryTitle(key)
    {
        if (key === "what") return qsTr("What does this do?")
        if (key === "why") return qsTr("Why is that light on?")
        if (key === "how") return qsTr("Show me how")
        return safetyNet.practice ? qsTr("End practice") : qsTr("Practice")
    }

    function entryNote(key)
    {
        if (key === "what") return qsTr("Touch a key, a fader or a list and read what it does. It is not operated.")
        if (key === "why") return qsTr("Touch a light on the stage map and read what holds it.")
        if (key === "how") return qsTr("Short steps for the things people do most.")
        return safetyNet.practice ? qsTr("The console goes back to where it was, then the lights are let go.")
                                  : qsTr("The lights stay as they are while you try things. Nothing reaches the stage, nothing is stored.")
    }

    /* ---------------- the menu behind the ? key ---------------- */
    Popup
    {
        id: menu
        objectName: "askMenu"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: UISettings.bigItemHeight * 7
        modal: true
        padding: UISettings.iconSizeDefault * 0.6

        background:
            Rectangle
            {
                color: UISettings.bgMedium
                radius: UISettings.radiusLarge
                border.color: UISettings.bgLight
                border.width: 1
            }

        contentItem:
            Column
            {
                spacing: ask.gap

                Text
                {
                    width: parent.width
                    text: qsTr("Ask the console")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.8
                    font.bold: true
                    color: UISettings.fgMain
                }

                Repeater
                {
                    model: ["what", "why", "how", "practice"]

                    Rectangle
                    {
                        objectName: "askEntry_" + modelData
                        visible: modelData !== "why" || stageMap.available
                        width: parent.width
                        height: visible ? entryColumn.implicitHeight + ask.gap * 2 : 0
                        radius: UISettings.radius * 1.5
                        color: entryArea.pressed ? UISettings.highlightPressed : UISettings.bgControl
                        border.width: 1
                        border.color: UISettings.bgLight

                        Column
                        {
                            id: entryColumn
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.margins: ask.gap * 1.5
                            spacing: 2
                            Text
                            {
                                width: parent.width
                                property string label: ask.entryTitle(modelData)
                                text: label
                                font.family: UISettings.robotoFontName
                                font.pixelSize: UISettings.textSizeDefault * 1.35
                                font.bold: true
                                color: UISettings.fgMain
                            }
                            Text
                            {
                                width: parent.width
                                text: ask.entryNote(modelData)
                                font.family: UISettings.robotoFontName
                                font.pixelSize: UISettings.textSizeDefault
                                color: UISettings.fgLight
                                wrapMode: Text.Wrap
                            }
                        }
                        MouseArea
                        {
                            id: entryArea
                            anchors.fill: parent
                            onClicked:
                            {
                                menu.close()
                                if (modelData === "what")
                                    ask.pointing = true
                                else if (modelData === "why")
                                    ask.whyRequested()
                                else if (modelData === "how")
                                    guideList.open()
                                else if (safetyNet.practice)
                                    safetyNet.endPractice()
                                else
                                    practiceQuestion.open()
                            }
                        }
                    }
                }

                SelahKey
                {
                    objectName: "askMenuClose"
                    width: parent.width
                    height: UISettings.iconSizeDefault * 1.3
                    textScale: 1.1
                    label: qsTr("Close")
                    onClicked: menu.close()
                }
            }
    }

    /* ---------------- an answer ---------------- */
    Popup
    {
        id: answerPopup
        objectName: "askAnswer"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: UISettings.bigItemHeight * 8
        modal: true
        padding: UISettings.iconSizeDefault * 0.6
        property var answer: ({})

        background:
            Rectangle
            {
                color: UISettings.bgMedium
                radius: UISettings.radiusLarge
                border.color: UISettings.accent
                border.width: 1
            }

        contentItem:
            Column
            {
                spacing: ask.gap

                Text
                {
                    objectName: "askAnswerTitle"
                    width: parent.width
                    property string label: answerPopup.answer.title !== undefined ? answerPopup.answer.title : ""
                    text: label
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.7
                    font.bold: true
                    color: UISettings.fgMain
                    wrapMode: Text.Wrap
                }
                Repeater
                {
                    model: answerPopup.answer.lines !== undefined ? answerPopup.answer.lines : []
                    Text
                    {
                        width: parent.width
                        property string label: modelData
                        text: label
                        font.family: UISettings.robotoFontName
                        font.pixelSize: UISettings.textSizeDefault * 1.2
                        color: UISettings.fgLight
                        wrapMode: Text.Wrap
                    }
                }
                SelahKey
                {
                    objectName: "askAnswerOk"
                    primary: true
                    width: parent.width
                    height: UISettings.iconSizeDefault * 1.4
                    textScale: 1.2
                    label: qsTr("OK")
                    onClicked: answerPopup.close()
                }
            }
    }

    /* ---------------- the guides ---------------- */
    Popup
    {
        id: guideList
        objectName: "askGuides"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: UISettings.bigItemHeight * 7
        modal: true
        padding: UISettings.iconSizeDefault * 0.6

        background:
            Rectangle
            {
                color: UISettings.bgMedium
                radius: UISettings.radiusLarge
                border.color: UISettings.bgLight
                border.width: 1
            }

        contentItem:
            Column
            {
                spacing: ask.gap * 0.8

                Text
                {
                    width: parent.width
                    text: qsTr("Show me how")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.8
                    font.bold: true
                    color: UISettings.fgMain
                }
                Repeater
                {
                    // read when the list is opened, not while the show loads
                    model: guideList.visible ? askConsole.guides : []
                    SelahKey
                    {
                        objectName: "askGuide" + index
                        width: parent.width
                        height: UISettings.iconSizeDefault * 1.25
                        textScale: 1.1
                        label: modelData.title
                        onClicked: ask.openGuide(modelData)
                    }
                }
                SelahKey
                {
                    objectName: "askGuidesClose"
                    width: parent.width
                    height: UISettings.iconSizeDefault * 1.25
                    textScale: 1.1
                    label: qsTr("Close")
                    onClicked: guideList.close()
                }
            }
    }

    /* A guide stays at the side while the person does what it says: the console underneath works */
    Popup
    {
        id: guideCard
        objectName: "askGuideCard"
        parent: Overlay.overlay
        x: parent ? parent.width - width - ask.gap * 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
        width: UISettings.bigItemHeight * 4.2
        modal: false
        closePolicy: Popup.NoAutoClose
        padding: UISettings.iconSizeDefault * 0.5
        property var guide: ({})

        background:
            Rectangle
            {
                color: UISettings.bgMedium
                radius: UISettings.radiusLarge
                border.color: UISettings.accent
                border.width: 2
            }

        contentItem:
            Column
            {
                spacing: ask.gap

                Text
                {
                    objectName: "askGuideTitle"
                    width: parent.width
                    property string label: guideCard.guide.title !== undefined ? guideCard.guide.title : ""
                    text: label
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.4
                    font.bold: true
                    color: UISettings.fgMain
                    wrapMode: Text.Wrap
                }
                Repeater
                {
                    model: guideCard.guide.steps !== undefined ? guideCard.guide.steps : []
                    Item
                    {
                        width: parent.width
                        height: stepText.implicitHeight
                        Text
                        {
                            id: stepNumber
                            text: (index + 1) + "."
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 1.15
                            font.bold: true
                            color: UISettings.accent
                        }
                        Text
                        {
                            id: stepText
                            x: UISettings.textSizeDefault * 1.8
                            width: parent.width - x
                            property string label: modelData
                            text: label
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 1.15
                            color: UISettings.fgLight
                            wrapMode: Text.Wrap
                        }
                    }
                }
                SelahKey
                {
                    objectName: "askGuideClose"
                    width: parent.width
                    height: UISettings.iconSizeDefault * 1.25
                    textScale: 1.1
                    label: qsTr("Close")
                    onClicked: guideCard.close()
                }
            }
    }

    /* ---------------- before Practice starts ---------------- */
    Popup
    {
        id: practiceQuestion
        objectName: "practiceQuestion"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: UISettings.bigItemHeight * 7
        modal: true
        padding: UISettings.iconSizeDefault * 0.6

        background:
            Rectangle
            {
                color: UISettings.bgMedium
                radius: UISettings.radiusLarge
                border.color: UISettings.accent
                border.width: 1
            }

        contentItem:
            Column
            {
                spacing: ask.gap

                Text
                {
                    width: parent.width
                    text: qsTr("Start practice?")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.8
                    font.bold: true
                    color: UISettings.fgMain
                }
                Text
                {
                    width: parent.width
                    text: qsTr("The lights and the wall stay exactly as they are now. Whatever you touch on the console changes " +
                               "the screen only: nothing reaches the stage and nothing is stored.\n\n" +
                               "Do not start it during a service: cues would not reach the stage either.\n\n" +
                               "Hold the key for a second to start. It ends when you touch End practice, or by itself after ten minutes without a touch. " +
                               "The console then goes back to where it is now.")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.15
                    color: UISettings.fgLight
                    wrapMode: Text.Wrap
                }
                Row
                {
                    width: parent.width
                    spacing: ask.gap
                    SelahKey
                    {
                        objectName: "practiceNotNow"
                        width: (parent.width - parent.spacing) / 2
                        height: UISettings.iconSizeDefault * 1.4
                        textScale: 1.2
                        label: qsTr("Not now")
                        onClicked: practiceQuestion.close()
                    }
                    /* Held for a second, like the stop key of a cue list: Practice holds the
                       lights, so a stray touch must not start it */
                    Rectangle
                    {
                        id: practiceStartKey
                        objectName: "practiceStart"
                        width: (parent.width - parent.spacing) / 2
                        height: UISettings.iconSizeDefault * 1.4
                        radius: UISettings.radiusLarge
                        color: startHold.pressed ? UISettings.highlightPressed : UISettings.accent
                        clip: true

                        Rectangle
                        {
                            visible: startHold.pressed
                            anchors.left: parent.left
                            anchors.bottom: parent.bottom
                            height: Math.max(5, parent.height * 0.14)
                            width: parent.width * startHold.progress
                            color: UISettings.accent
                        }
                        Text
                        {
                            anchors.centerIn: parent
                            property string label: qsTr("Hold to start practice")
                            text: label
                            font.family: UISettings.robotoFontName
                            font.pixelSize: UISettings.textSizeDefault * 1.2
                            font.bold: true
                            color: startHold.pressed ? UISettings.fgMain : UISettings.fgOnAccent
                        }
                        MouseArea
                        {
                            id: startHold
                            anchors.fill: parent
                            property real progress: 0
                            onPressed: { progress = 0; startAnim.restart() }
                            onReleased: { startAnim.stop(); progress = 0 }
                            onCanceled: { startAnim.stop(); progress = 0 }

                            NumberAnimation
                            {
                                id: startAnim
                                target: startHold
                                property: "progress"
                                from: 0
                                to: 1
                                duration: 1000
                                onFinished:
                                {
                                    if (startHold.pressed)
                                    {
                                        practiceQuestion.close()
                                        safetyNet.startPractice()
                                    }
                                }
                            }
                        }
                    }
                }
            }
    }
}
