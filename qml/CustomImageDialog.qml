// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

FileDialog {
    id: customImageDialog
    required property var host
    title: host.customImageUsesRom ? host.t("customRomDialog") : host.t("customFaiDialog")
    fileMode: FileDialog.OpenFile
    nameFilters: host.customImageUsesRom ? [host.t("romImages")] : [host.t("faiImages")]

    onAccepted: host.applyCustomImage(selectedFile)
}
