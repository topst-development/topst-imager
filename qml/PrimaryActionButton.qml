// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic

Button {
    id: primaryControl
    required property var theme
    hoverEnabled: true

    background: Rectangle {
        radius: 7
        color: !primaryControl.enabled ? primaryControl.theme.inactiveColor : (primaryControl.down ? (primaryControl.theme.darkMode ? "#0E639C" : "#005A9E") : (primaryControl.hovered ? (primaryControl.theme.darkMode ? "#3794FF" : "#106EBE") : primaryControl.theme.activeColor))
        border.color: primaryControl.enabled ? color : primaryControl.theme.borderColor
        border.width: 1
        Behavior on color {
            ColorAnimation {
                duration: 120
            }
        }
    }

    contentItem: Text {
        text: primaryControl.text
        color: primaryControl.enabled ? primaryControl.theme.accentForegroundColor : primaryControl.theme.mutedColor
        font.pixelSize: 13
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    HoverHandler {
        enabled: primaryControl.enabled
        cursorShape: Qt.PointingHandCursor
    }
}
