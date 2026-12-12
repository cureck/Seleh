/*
  Q Light Controller Plus
  VCPageArea.qml

  Copyright (c) Massimo Callegari

  Modified for Selah (2026): a page that is a little too large is drawn to fit.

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
import QtQuick.Controls

import org.qlcplus.classes 1.0

Rectangle
{
    id: pageArea
    anchors.fill: parent
    color: "transparent"

    property int page: -1

    /* Selah: a page that is a little too large for the room it has is drawn a little
       smaller, so that nothing sits under the tray or needs scrolling. Only the drawing
       is scaled: the layout in the show is not touched, and while the page is being
       edited it is shown at its own size. A page much larger than the screen scrolls as before */
    property real fitScale:
    {
        if (fitWidth <= 0 || fitHeight <= 0 || virtualConsole.editMode)
            return 1.0
        var s = Math.min(width / fitWidth, height / fitHeight)
        // a console-only start fills the monitor it is on: the page may grow as well (up to double)
        if (s > 1.0)
            return consoleOnly ? Math.min(s, 2.0) : 1.0
        return (s >= 0.85) ? s : 1.0
    }

    /* A console-only start fits the part of the page that is in use, so that a page laid out
       smaller than the screen fills it; the keeper's start shows the whole page */
    readonly property bool consoleOnly: qlcplus.accessMask === App.AC_VCControl
    readonly property real fitWidth: (consoleOnly && !virtualConsole.editMode && pageSize.usedWidth > 0) ? pageSize.usedWidth : pageSize.contentWidth
    readonly property real fitHeight: (consoleOnly && !virtualConsole.editMode && pageSize.usedHeight > 0) ? pageSize.usedHeight : pageSize.contentHeight

    /* renderPage() writes the size of the page here, and the size of the part in use */
    QtObject
    {
        id: pageSize
        property real contentWidth: 0
        property real contentHeight: 0
        property real usedWidth: 0
        property real usedHeight: 0
    }

    onPageChanged: virtualConsole.renderPage(pageSize, vcPage.contentItem, page)

    /* Selah: the id of the console control under a point of this area (the innermost one:
       a key inside a frame, not the frame), or -1. Used by "What does this do?" */
    function widgetAt(px, py)
    {
        var item = vcPage.contentItem
        var point = pageArea.mapToItem(item, px, py)
        var found = -1
        while (item)
        {
            var child = item.childAt(point.x, point.y)
            if (!child)
                break
            point = item.mapToItem(child, point.x, point.y)
            if (child.wObj !== undefined && child.wObj !== null && child.wObj.id !== undefined)
                found = child.wObj.id
            item = child
        }
        return found
    }

    Flickable
    {
        id: vcPage
        objectName: "vcPage" + page
        anchors.fill: parent
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: pageArea.fitWidth * pageArea.fitScale
        contentHeight: pageArea.fitHeight * pageArea.fitScale

        Binding { target: vcPage.contentItem; property: "scale"; value: pageArea.fitScale }
        Binding { target: vcPage.contentItem; property: "transformOrigin"; value: Item.TopLeft }

        MouseArea
        {
            anchors.fill: parent
            onClicked: virtualConsole.resetWidgetSelection()
        }

        ScrollBar.vertical: CustomScrollBar { }
        ScrollBar.horizontal : CustomScrollBar { orientation: Qt.Horizontal }
    }
}
