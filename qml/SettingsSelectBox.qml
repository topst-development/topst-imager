// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic

ComboBox {
    id: control

    required property var theme

    textRole: "label"
    valueRole: "value"
    hoverEnabled: true
    implicitHeight: 40
    leftPadding: 12
    rightPadding: 38

    HoverHandler {
        enabled: control.enabled
        cursorShape: Qt.PointingHandCursor
    }

    contentItem: Text {
        leftPadding: control.leftPadding
        rightPadding: control.rightPadding
        text: control.displayText
        color: control.theme.titleColor
        font.pixelSize: 13
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Text {
        x: control.width - width - 13
        y: Math.round((control.height - height) / 2)
        text: control.popup.visible ? "▴" : "▾"
        color: control.theme.mutedColor
        font.pixelSize: 15
    }

    background: Rectangle {
        color: control.theme.darkMode ? "#1C252C" : "#FFFFFF"
        border.color: control.activeFocus || control.popup.visible
                      ? control.theme.accentColor : control.theme.borderColor
        border.width: control.activeFocus || control.popup.visible ? 2 : 1
        radius: 6
    }

    delegate: ItemDelegate {
        id: optionDelegate
        required property int index
        required property var modelData
        width: control.width - 2
        height: 38
        padding: 0
        highlighted: control.highlightedIndex === index

        contentItem: Text {
            leftPadding: 11
            rightPadding: 11
            text: optionDelegate.modelData.label
            color: control.currentIndex === optionDelegate.index
                   ? control.theme.accentColor : control.theme.titleColor
            font.pixelSize: 13
            font.bold: control.currentIndex === optionDelegate.index
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        background: Rectangle {
            color: optionDelegate.highlighted
                   ? (control.theme.darkMode ? "#263743" : "#EDF6FB")
                   : "transparent"
            radius: 4
        }
    }

    popup: Popup {
        y: control.height + 4
        width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + 2, 210)
        padding: 1

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            boundsBehavior: Flickable.StopAtBounds
            ScrollIndicator.vertical: ScrollIndicator { }
        }

        background: Rectangle {
            color: control.theme.cardColor
            border.color: control.theme.borderColor
            radius: 6
        }
    }
}
