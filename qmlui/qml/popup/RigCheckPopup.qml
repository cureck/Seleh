/*
  Selah
  RigCheckPopup.qml

  Modified for Selah (2026): new file.

  The rig check on screen: one question at a time, answered with one touch.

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
    id: rigPopup
    objectName: "rigCheckPopup"
    parent: mainView
    anchors.centerIn: parent
    width: Math.min(mainView.width * 0.72, UISettings.bigItemHeight * 12)
    height: Math.min(mainView.height * 0.82, UISettings.bigItemHeight * 7.5)
    modal: true
    closePolicy: Popup.NoAutoClose
    padding: UISettings.iconSizeDefault * 0.6

    /* "intro" before the first question, then "question", then "done" */
    readonly property string stage: rigCheck.running ? "question" : (rigCheck.finished ? "done" : "intro")
    readonly property real keyHeight: UISettings.iconSizeDefault * 1.7

    onVisibleChanged: if (typeof mainView !== "undefined" && mainView) mainView.setDimScreen(visible)

    function leave()
    {
        if (rigCheck.running)
            rigCheck.stop()
        else
        {
            rigCheck.close()
            rigPopup.close()
        }
    }

    background:
        Rectangle
        {
            color: UISettings.bgMedium
            radius: UISettings.radiusLarge
            border.color: UISettings.bgLight
            border.width: 1
        }

    /* One large key. The whole face takes the touch */
    component BigKey: Rectangle
    {
        id: key
        property string label: ""
        property bool primary: false
        signal clicked()

        Layout.fillWidth: true
        Layout.preferredHeight: rigPopup.keyHeight
        radius: UISettings.radiusLarge
        color: keyArea.pressed ? UISettings.highlightPressed
                               : (primary ? UISettings.accent : UISettings.bgControl)
        border.width: 1
        border.color: primary ? UISettings.accent : UISettings.bgLight

        Text
        {
            anchors.centerIn: parent
            text: key.label
            font.family: UISettings.robotoFontName
            font.pixelSize: UISettings.textSizeDefault * 1.5
            font.bold: true
            color: key.primary && !keyArea.pressed ? UISettings.fgOnAccent : UISettings.fgMain
        }

        MouseArea
        {
            id: keyArea
            anchors.fill: parent
            onClicked: key.clicked()
        }
    }

    contentItem:
        ColumnLayout
        {
            spacing: UISettings.iconSizeDefault * 0.4

            /* Heading */
            RowLayout
            {
                Layout.fillWidth: true

                Text
                {
                    Layout.fillWidth: true
                    text: rigPopup.stage === "question"
                          ? qsTr("Rig check, question %1 of %2").arg(rigCheck.stepNumber).arg(rigCheck.stepCount)
                          : qsTr("Rig check")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.1
                    color: UISettings.fgLight
                }
            }

            /* Before the first question */
            ColumnLayout
            {
                visible: rigPopup.stage === "intro"
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: UISettings.iconSizeDefault * 0.4

                Text
                {
                    Layout.fillWidth: true
                    text: qsTr("A few questions only the room can answer")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 2
                    font.bold: true
                    color: UISettings.fgMain
                    wrapMode: Text.Wrap
                }

                Text
                {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    text: qsTr("Selah lights or moves something on stage, then asks what you saw. " +
                               "Answer Yes or No, or Skip if you cannot tell.\n\n" +
                               "This takes over the lights while it runs, so do not start it during a service. " +
                               "Each change is given back when you answer. The answers are saved as a short report next to the show.")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.25
                    color: UISettings.fgLight
                    wrapMode: Text.Wrap
                    verticalAlignment: Text.AlignTop
                }

                RowLayout
                {
                    Layout.fillWidth: true
                    spacing: UISettings.iconSizeDefault * 0.4

                    BigKey
                    {
                        objectName: "rigCheckCancel"
                        label: qsTr("Not now")
                        onClicked: rigPopup.leave()
                    }
                    BigKey
                    {
                        objectName: "rigCheckStart"
                        label: qsTr("Start the check")
                        primary: true
                        onClicked: rigCheck.start()
                    }
                }
            }

            /* One question */
            ColumnLayout
            {
                visible: rigPopup.stage === "question"
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: UISettings.iconSizeDefault * 0.4

                Text
                {
                    Layout.fillWidth: true
                    text: rigCheck.title
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.3
                    font.bold: true
                    color: UISettings.accent
                    wrapMode: Text.Wrap
                }

                Text
                {
                    objectName: "rigCheckQuestion"
                    Layout.fillWidth: true
                    text: rigCheck.question
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 2
                    font.bold: true
                    color: UISettings.fgMain
                    wrapMode: Text.Wrap
                }

                Text
                {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    text: rigCheck.hint
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.25
                    color: UISettings.fgLight
                    wrapMode: Text.Wrap
                    verticalAlignment: Text.AlignTop
                }

                RowLayout
                {
                    Layout.fillWidth: true
                    spacing: UISettings.iconSizeDefault * 0.4

                    BigKey
                    {
                        objectName: "rigCheckYes"
                        label: qsTr("Yes")
                        onClicked: rigCheck.answer("yes")
                    }
                    BigKey
                    {
                        objectName: "rigCheckNo"
                        label: qsTr("No")
                        onClicked: rigCheck.answer("no")
                    }
                    BigKey
                    {
                        objectName: "rigCheckSkip"
                        label: qsTr("Skip")
                        onClicked: rigCheck.answer("skip")
                    }
                }

                BigKey
                {
                    objectName: "rigCheckStop"
                    Layout.preferredHeight: rigPopup.keyHeight * 0.7
                    label: qsTr("Stop the check and give the lights back")
                    onClicked: rigCheck.stop()
                }
            }

            /* The answers */
            ColumnLayout
            {
                visible: rigPopup.stage === "done"
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: UISettings.iconSizeDefault * 0.3

                Text
                {
                    Layout.fillWidth: true
                    text: qsTr("Done. The lights are yours again.")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 2
                    font.bold: true
                    color: UISettings.fgMain
                    wrapMode: Text.Wrap
                }

                ListView
                {
                    id: resultList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: UISettings.iconSizeDefault * 0.25
                    model: rigCheck.results
                    boundsBehavior: Flickable.StopAtBounds
                    // a bar shows that the list goes on below
                    ScrollBar.vertical: ScrollBar { policy: resultList.contentHeight > resultList.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }

                    delegate:
                        Column
                        {
                            width: resultList.width
                            spacing: 2

                            Text
                            {
                                width: parent.width
                                text: (index + 1) + ". " + modelData.title + ": " + modelData.answer
                                font.family: UISettings.robotoFontName
                                font.pixelSize: UISettings.textSizeDefault * 1.15
                                font.bold: true
                                color: UISettings.fgMain
                                wrapMode: Text.Wrap
                            }
                            Text
                            {
                                width: parent.width
                                visible: text !== ""
                                text: modelData.text
                                font.family: UISettings.robotoFontName
                                font.pixelSize: UISettings.textSizeDefault * 1.05
                                color: UISettings.fgLight
                                wrapMode: Text.Wrap
                            }
                        }
                }

                Text
                {
                    Layout.fillWidth: true
                    visible: rigCheck.needsSave
                    text: qsTr("One setting was changed and kept. Save the show to keep it.")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault * 1.15
                    font.bold: true
                    color: UISettings.accent
                    wrapMode: Text.Wrap
                }

                Text
                {
                    objectName: "rigCheckReportPath"
                    Layout.fillWidth: true
                    text: rigCheck.reportPath !== ""
                          ? qsTr("Report saved: %1").arg(rigCheck.reportPath)
                          : qsTr("The report could not be saved. Take a photo of this screen instead.")
                    font.family: UISettings.robotoFontName
                    font.pixelSize: UISettings.textSizeDefault
                    color: UISettings.fgMedium
                    wrapMode: Text.WrapAnywhere
                }

                BigKey
                {
                    objectName: "rigCheckClose"
                    label: qsTr("Close")
                    primary: true
                    onClicked: rigPopup.leave()
                }
            }
        }
}
