/*
  Q Light Controller Plus
  QLCPlusFader.qml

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
import QtQuick.Controls.Basic

import "."

Slider
{
    id: slider
    width: 32
    height: 100
    orientation: Qt.Vertical
    from: 0
    to: 255
    stepSize: 1.0
    wheelEnabled: true

    property Gradient handleGradient: defaultGradient
    property Gradient handleGradientHover: defaultGradientHover
    property color trackColor: defaultTrackColor
    property real scaleFactor: 1.0

    /* Selah: with followFinger the fader moves by as much as the finger moves, from where
       it stands. A touch away from the handle does not make it jump there, and a tap
       changes nothing. Used on the console pages */
    property bool followFinger: false
    /** With followFinger: the value the finger asks for */
    signal fingerMoved(real newValue)

    MouseArea
    {
        anchors.fill: parent
        z: 2
        enabled: slider.followFinger
        visible: enabled
        preventStealing: true

        property real startValue: 0
        property real startPos: 0
        property real lastSent: -1
        property bool dragging: false

        onPressed: (mouse) =>
        {
            startValue = slider.value
            lastSent = slider.value
            startPos = slider.vertical ? mouse.y : mouse.x
            dragging = false
        }
        onPositionChanged: (mouse) =>
        {
            var pos = slider.vertical ? mouse.y : mouse.x
            var travel = slider.vertical ? slider.availableHeight - slider.handle.height
                                         : slider.availableWidth - slider.handle.width
            if (travel <= 0)
                return
            // a few pixels of slack, so that a tap is a tap
            if (!dragging && Math.abs(pos - startPos) < 4)
                return
            dragging = true
            var delta = (slider.vertical ? startPos - pos : pos - startPos) / travel * (slider.to - slider.from)
            var v = Math.round(Math.max(slider.from, Math.min(slider.to, startValue + delta)))
            // the new value is handed out, not written here: writing "value" from this
            // side would cut the fader off from whatever its value is bound to
            if (v !== lastSent)
            {
                lastSent = v
                slider.fingerMoved(v)
            }
        }
        onWheel: (wheel) => wheel.accepted = false
    }

    property color defaultTrackColor: UISettings.highlight
    // the grip line across the cap
    property color handleLineColor: "#14161A"
    property Gradient defaultGradient:
        Gradient
        {
            GradientStop { position: 0; color: "#F4F6F9" }
            GradientStop { position: 1.0; color: "#BFC7D2" }
        }

    property Gradient defaultGradientHover:
        Gradient
        {
            GradientStop { position: 0; color: "#FFFFFF" }
            GradientStop { position: 1.0; color: "#DDE3EB" }
        }

    background:
        Rectangle
        {
            y: slider.leftPadding
            x: slider.topPadding + slider.availableWidth / 2 - width / 2
            //implicitWidth: 5
            implicitHeight: slider.height
            width: Math.max(6, Math.round(slider.handle.width * 0.2))
            height: slider.availableHeight
            radius: width / 2
            color: trackColor
            Rectangle
            {
                width: parent.width
                height: slider.visualPosition * parent.height
                color: UISettings.bgLight
                radius: parent.radius
            }
        }

    handle:
        Rectangle
        {
            y: slider.leftPadding + slider.visualPosition * (slider.availableHeight - height)
            x: slider.topPadding + slider.availableWidth / 2 - width / 2
            // shrink to fit the available width, up to the default size
            implicitWidth: Math.min(UISettings.iconSizeDefault * slider.scaleFactor, slider.width)
            implicitHeight: implicitWidth * 0.62
            gradient: pressed ? handleGradientHover : handleGradient
            border.color: UISettings.borderColorDark
            border.width: 1
            radius: UISettings.radius * 1.2

            Rectangle
            {
                anchors.centerIn: parent
                width: parent.width * 0.6
                height: Math.max(2, Math.round(parent.height * 0.1))
                radius: height / 2
                color: slider.handleLineColor
            }
        }
}
