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
