// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick

Item {
    id: marker

    required property color markerColor
    property bool pulseActive: false

    width: 22
    height: 22

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: "transparent"
        opacity: 0.45
        border.width: 2
        border.color: marker.markerColor
    }

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: "transparent"
        visible: marker.pulseActive
        border.width: 3
        border.color: marker.markerColor

        SequentialAnimation on opacity {
            running: marker.pulseActive && marker.visible
            loops: Animation.Infinite

            NumberAnimation {
                from: 1.0
                to: 0.25
                duration: 250
                easing.type: Easing.InOutSine
            }
            NumberAnimation {
                from: 0.25
                to: 1.0
                duration: 250
                easing.type: Easing.InOutSine
            }
        }
    }
}
