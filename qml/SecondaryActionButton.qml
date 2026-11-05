// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic

Button {
    id: secondaryControl
    required property var theme
    hoverEnabled: true

    background: Rectangle {
        radius: 7
        color: secondaryControl.down ? secondaryControl.theme.inactiveColor : (secondaryControl.hovered ? (secondaryControl.theme.darkMode ? "#333337" : "#F3F3F3") : secondaryControl.theme.cardColor)
        border.color: secondaryControl.hovered ? secondaryControl.theme.activeColor : secondaryControl.theme.borderColor
        border.width: 1
        Behavior on color {
            ColorAnimation {
                duration: 120
            }
        }
        Behavior on border.color {
            ColorAnimation {
                duration: 120
            }
        }
    }

    contentItem: Text {
        text: secondaryControl.text
        color: secondaryControl.hovered ? secondaryControl.theme.activeColor : secondaryControl.theme.titleColor
        font.pixelSize: 13
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
}
