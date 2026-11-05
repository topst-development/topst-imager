// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    required property var host
    color: host.cardColor
    radius: 10
    border.color: host.borderColor
    border.width: 1
    ColumnLayout {
        anchors.centerIn: parent
        spacing: 20
        Text {
            text: "🎉"
            font.pixelSize: 64
            Layout.alignment: Qt.AlignHCenter
        }
        Text {
            text: host.t("success")
            color: host.titleColor
            font.pixelSize: 20
            font.bold: true
            Layout.alignment: Qt.AlignHCenter
        }
    }
}
