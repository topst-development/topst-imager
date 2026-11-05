// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Popup {
    id: settingsPopup
    required property var host
    objectName: "settingsPopup"
    property string pendingLanguage: host.uiLanguage
    property string originalLanguage: host.uiLanguage
    property bool languageSaved: false
    readonly property var languageOptions: [
        { value: "ko", label: "한국어" },
        { value: "en", label: "English" },
        { value: "ja", label: "日本語" },
        { value: "zh", label: "简体中文" },
        { value: "tw", label: "繁體中文" },
        { value: "th", label: "ไทย" },
        { value: "de", label: "Deutsch" }
    ]
    function languageIndex(languageCode) {
        for (let index = 0; index < languageOptions.length; ++index) {
            if (languageOptions[index].value === languageCode)
                return index;
        }
        return 0;
    }
    function discardChanges() {
        pendingLanguage = originalLanguage;
        host.uiLanguage = originalLanguage;
        close();
    }
    function previewLanguage(languageCode) {
        pendingLanguage = languageCode;
        host.uiLanguage = languageCode;
    }
    function saveChanges() {
        host.uiLanguage = pendingLanguage;
        AppSettings.language = pendingLanguage;
        languageSaved = true;
        close();
    }
    anchors.centerIn: Overlay.overlay
    width: 360
    height: 350
    padding: 16
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onAboutToShow: {
        originalLanguage = host.uiLanguage;
        pendingLanguage = host.uiLanguage;
        languageSaved = false;
    }
    onAboutToHide: {
        if (!languageSaved) {
            pendingLanguage = originalLanguage;
            host.uiLanguage = originalLanguage;
        }
    }

    background: Rectangle {
        color: host.cardColor
        border.color: host.borderColor
        radius: 8
    }

    contentItem: ColumnLayout {
        spacing: 10

        Text {
            text: host.t("options")
            color: host.titleColor
            font.pixelSize: 18
            font.bold: true
        }

        Text {
            text: host.t("language")
            color: host.bodyColor
            font.pixelSize: 13
            Layout.topMargin: 4
        }

        SettingsSelectBox {
            id: languageSelectBox
            objectName: "settingsLanguageSelectBox"
            theme: host
            model: settingsPopup.languageOptions
            currentIndex: settingsPopup.languageIndex(settingsPopup.pendingLanguage)
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            onActivated: function (index) {
                settingsPopup.previewLanguage(
                    settingsPopup.languageOptions[index].value);
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            Layout.topMargin: 6
            Layout.bottomMargin: 2
            color: host.borderColor
        }

        SecondaryActionButton {
            objectName: "settingsUserGuideButton"
            theme: host
            text: host.t("openUserGuide") + "  ↗"
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            onClicked: AppSupport.openUserGuide()
        }

        SecondaryActionButton {
            objectName: "settingsCommunityButton"
            theme: host
            text: host.t("askCommunity") + "  ↗"
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            onClicked: AppSupport.openCommunity()
        }

        Item {
            Layout.fillHeight: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            SecondaryActionButton {
                theme: host
                objectName: "settingsCancelButton"
                text: host.t("cancel")
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                onClicked: settingsPopup.discardChanges()
            }

            PrimaryActionButton {
                theme: host
                objectName: "settingsSaveButton"
                text: host.t("save")
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                onClicked: {
                    settingsPopup.saveChanges();
                }
            }
        }
    }
}
