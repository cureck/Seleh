/*
  Q Light Controller Plus
  UISettings.qml

  Copyright (c) Massimo Callegari

  Modified for Selah (2026): new default palette, typeface and shape tokens.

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

pragma Singleton

import QtQuick

QtObject
{
    /* The interface typeface. The property keeps its upstream name so that
       the rest of the QML tree needs no change. Roboto Condensed is still
       bundled, since Virtual Console widgets saved in projects refer to it */
    property string robotoFontName: "Selah Sans"
    property string fontAwesomeFontName: "Font Awesome 7 Free"

    property real scalingFactor: 1.0

    /* Colors */
    property color bgStronger:      "#101216"
    property color bgStrong:        "#171A1F"
    property color bgMedium:        "#1F2329"
    property color bgControl:       "#2D333B"
    property color bgLight:         "#3E4652"
    property color bgLighter:       "#5C6675"
    property color bgFixtureOdd:    "#242B2A"
    property color bgFixtureEven:   "#25282F"

    property color fgMain:          "#F1F3F6"
    property color fgMedium:        "#8791A0"
    property color fgLight:         "#B4BCC8"

    property color sectionHeader:     "#262E3A"
    property color sectionHeaderDiv:  "#161A20"
    property color highlight:         "#3A6BE0"
    property color highlightPressed:  "#274CA6"
    property color hover:             "#C9D1DC"
    property color selection:         "#FFB27A"
    property color activeDropArea:    "#6FE3A1"
    property color borderColorDark:   "#0B0D10"

    property color toolbarStartMain:  "#171A1F"
    property color toolbarStartSub:   "#171A1F"
    property color toolbarEnd:        "#171A1F"
    property color toolbarHoverStart: "#272C34"
    property color toolbarHoverEnd:   "#272C34"

    property color toolbarSelectionMain: "#FFB27A"
    property color toolbarSelectionSub:  "#FFB27A"

    /* Selah additions. "accent" is the warm colour that marks what is live
       or current (a nod to the bastard amber gel); "highlight" above is the
       cool colour for hover, focus and editing. */
    property color accent:          "#FFB27A"
    property color bgHover:         "#39414C"
    property color borderSoft:      "#333A44"
    property color fgOnAccent:      "#20140B"
    property real  radius:          screenPixelDensity * scalingFactor * 1.1
    property real  radiusLarge:     screenPixelDensity * scalingFactor * 2.2

    /* Sizes */
    property int  textSizeDefault:  screenPixelDensity * scalingFactor * 4.5
    property real iconSizeDefault:  screenPixelDensity * scalingFactor * 10 // more or less the size of a finger
    property real iconSizeMedium:   screenPixelDensity * scalingFactor * 8
    property real listItemHeight:   screenPixelDensity * scalingFactor * 7
    property real mediumItemHeight: screenPixelDensity * scalingFactor * 15
    property real bigItemHeight:    screenPixelDensity * scalingFactor * 25
    property real scrollBarWidth:   screenPixelDensity * scalingFactor * 6
    property real sidePanelWidth:   screenPixelDensity * scalingFactor * 50

    /* True while an in-app QML drag (channels, functions, fixtures, VC
       widgets...) is in progress anywhere in the UI. MainView's full-window
       fileDropArea (used for OS file drag & drop) watches this to get out of
       the way: being a high z, full-window overlay, it would otherwise
       always win Qt's drag hit test over any nested DropArea underneath it
       and starve it of position updates, regardless of "keys" filtering. */
    property bool internalDragActive: false

    /* Channel properties column widths */
    property real chPropsModesWidth: bigItemHeight * 1.2
    property real chPropsFlagsWidth: bigItemHeight * 1.3
    property real chPropsCanFadeWidth: bigItemHeight * 0.7
    property real chPropsPrecedenceWidth: bigItemHeight * 1.2
    property real chPropsModifierWidth: bigItemHeight
}
