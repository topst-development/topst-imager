// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include <QtTest>
#include "AppVersion.h"

#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEventLoop>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QMimeData>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QThread>

#include "src/FwdnManager.h"
#include "src/OsCatalog.h"
#include "src/device/DeviceManager.h"
#include "src/device/SerialPortManager.h"
#include "src/driver/DriverInstaller.h"
#include "src/fwdn/FwdnToolResolver.h"
#include "src/local/LocalImageManager.h"
#include "src/network/AiNetworkManager.h"
#include "src/package/PackageManager.h"
#include "src/settings/AppSettings.h"
#include "src/support/AppSupport.h"

namespace {
struct QmlFixture
{
    FwdnManager flasher;
    OsCatalog catalog;
    DeviceManager devices{QString(), {QStringLiteral("ai-g")}};
    SerialPortManager serialPorts;
    SerialPortManager d3UsbAccess{nullptr, SerialPortManager::DeviceKind::D3Usb};
    DriverInstaller driver;
    LocalImageManager images;
    AiNetworkManager aiNetwork;
    PackageManager packages;
    AppSettings settings;
    AppSupport support;
    QQmlApplicationEngine engine;

    QmlFixture()
    {
        auto *context = engine.rootContext();
        context->setContextProperty("Flasher", &flasher);
        context->setContextProperty("OsCatalog", &catalog);
        context->setContextProperty("DeviceManager", &devices);
        context->setContextProperty("SerialPortManager", &serialPorts);
        context->setContextProperty("D3UsbAccess", &d3UsbAccess);
        context->setContextProperty("DriverInstaller", &driver);
        context->setContextProperty("LocalImageManager", &images);
        context->setContextProperty("AiNetworkManager", &aiNetwork);
        context->setContextProperty("PackageManager", &packages);
        context->setContextProperty("AppSettings", &settings);
        context->setContextProperty("AppSupport", &support);
    }
};

void settle(QQuickWindow *window)
{
    window->show();
    for (int index = 0; index < 10; ++index) {
        window->update();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        QThread::msleep(10);
    }
}

bool visibleTextContains(QQuickWindow *window, const QString &needle)
{
    for (QQuickItem *item : window->findChildren<QQuickItem *>()) {
        if (item->isVisible()
            && item->property("text").toString().contains(needle)) {
            return true;
        }
    }
    return false;
}

QQuickItem *dropArea(QQuickWindow *window)
{
    for (QQuickItem *item : window->findChildren<QQuickItem *>()) {
        if (QByteArray(item->metaObject()->className())
                .startsWith("QQuickDropArea")) {
            return item;
        }
    }
    return nullptr;
}

bool dropLocalFile(QQuickWindow *window, QQuickItem *area,
                   const QString &path)
{
    const QPointF position = area->mapToScene(
        QPointF(area->width() / 2, area->height() / 2));
    QMimeData mime;
    mime.setUrls({QUrl::fromLocalFile(path)});
    const auto actions = Qt::CopyAction | Qt::MoveAction;
    QDragEnterEvent enter(position, actions, &mime,
                          Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &enter);
    if (!enter.isAccepted())
        return false;
    QDragMoveEvent move(position, actions, &mime,
                        Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &move);
    if (!move.isAccepted())
        return false;
    QDropEvent drop(position, actions, &mime,
                    Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &drop);
    QCoreApplication::processEvents();
    return drop.isAccepted() && drop.dropAction() == Qt::CopyAction;
}

// The repository bundles Windows FWDN tools only. Where a board's tool files
// are absent (for example Linux builds), create empty placeholders in the
// build directory so custom-image validation can be exercised.
void ensureBundledToolPlaceholders()
{
    const QString applicationDirectory = QCoreApplication::applicationDirPath();
    for (const QString &deviceId : {QStringLiteral("d3-g"),
                                    QStringLiteral("ai-g"),
                                    QStringLiteral("vcp-g")}) {
        const FwdnToolDefinition definition =
            FwdnToolResolver::definitionForDevice(deviceId);
        const QDir toolDirectory(FwdnToolResolver::bundledToolDirectory(
            deviceId, applicationDirectory));
        const QStringList files = QStringList{definition.executableName}
            + definition.runtimeFiles + definition.supportFiles;
        for (const QString &relativePath : files) {
            const QString path = toolDirectory.filePath(relativePath);
            if (QFileInfo::exists(path))
                continue;
            QDir().mkpath(QFileInfo(path).absolutePath());
            QFile placeholder(path);
            QVERIFY2(placeholder.open(QIODevice::WriteOnly),
                     qPrintable(path));
        }
    }
}
}

class QmlIntegrationTests : public QObject
{
    Q_OBJECT

private slots:
    void d3UsbAccessRejectsUnselectedDevice();
    void d3UsbPermissionGatesFlashing();
    void serialPermissionButtons_data();
    void serialPermissionButtons();
    void initTestCase();
    void packagedQmlWorkflow();
    void liveQmlLoads();
};

void QmlIntegrationTests::initTestCase()
{
    QCoreApplication::setApplicationName(QStringLiteral("TOPST Imager Tests"));
    QCoreApplication::setApplicationVersion(QStringLiteral(TOPST_IMAGER_VERSION));
    QCoreApplication::setOrganizationName(QStringLiteral("Telechips"));
    QSettings().clear();
    QImageReader::setAllocationLimit(384);
}

void QmlIntegrationTests::packagedQmlWorkflow()
{
    ensureBundledToolPlaceholders();
    QmlFixture fixture;
    fixture.engine.load(QUrl(
        QStringLiteral("qrc:/qt/qml/TopstTest/qml/main.qml")));
    QVERIFY(!fixture.engine.rootObjects().isEmpty());
    auto *window = qobject_cast<QQuickWindow *>(
        fixture.engine.rootObjects().first());
    QVERIFY(window);
    settle(window);

    QCOMPARE(window->width(), 910);
    QCOMPARE(window->height(), 610);
    QCOMPARE(window->title(), QStringLiteral("TOPST Imager v") + QStringLiteral(TOPST_IMAGER_VERSION));

    window->setProperty("uiLanguage", QStringLiteral("en"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("stepNames").toList().value(0).toString(),
             QStringLiteral("Select Device"));

    window->setProperty("uiLanguage", QStringLiteral("ja"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("stepNames").toList().value(0).toString(),
             QString::fromUtf8("デバイスを選択"));

    window->setProperty("uiLanguage", QStringLiteral("zh"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("stepNames").toList().value(0).toString(),
             QString::fromUtf8("选择设备"));

    window->setProperty("uiLanguage", QStringLiteral("tw"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("stepNames").toList().value(0).toString(),
             QString::fromUtf8("選擇裝置"));

    window->setProperty("uiLanguage", QStringLiteral("th"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("stepNames").toList().value(0).toString(),
             QString::fromUtf8("เลือกอุปกรณ์"));

    window->setProperty("uiLanguage", QStringLiteral("de"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("stepNames").toList().value(0).toString(),
             QString::fromUtf8("Gerät auswählen"));

    window->setProperty("uiLanguage", QStringLiteral("ko"));
    QCoreApplication::processEvents();

    QObject *settings = window->findChild<QObject *>("settingsPopup");
    QObject *settingsButton = window->findChild<QObject *>("settingsButton");
    QVERIFY(settings);
    QVERIFY(settingsButton);
    QVERIFY(settingsButton->property("hoverEnabled").toBool());
    QMetaObject::invokeMethod(settings, "open");
    settle(window);
    QObject *languageSelectBox = settings->findChild<QObject *>(
        "settingsLanguageSelectBox");
    QObject *communityButton = settings->findChild<QObject *>(
        "settingsCommunityButton");
    QObject *userGuideButton = settings->findChild<QObject *>(
        "settingsUserGuideButton");
    QVERIFY(languageSelectBox);
    QVERIFY(userGuideButton);
    QVERIFY(communityButton);
    QCOMPARE(userGuideButton->property("text").toString(),
             QString::fromUtf8("TOPST Imager 사용자 가이드  ↗"));
    QCOMPARE(communityButton->property("text").toString(),
             QString::fromUtf8("커뮤니티에서 질문하기  ↗"));
    QVERIFY(!settings->findChild<QObject *>("settingsThemeSelectBox"));
    QObject *aiPermissionButton = window->findChild<QObject *>(
        "aiPermissionButton");
    QObject *vcpPermissionButton = window->findChild<QObject *>(
        "vcpPermissionButton");
    QVERIFY(aiPermissionButton);
    QVERIFY(vcpPermissionButton);
    QCOMPARE(aiPermissionButton->property("text").toString(),
             QString::fromUtf8("임시 권한 설정"));
    QCOMPARE(vcpPermissionButton->property("text").toString(),
             QString::fromUtf8("임시 권한 설정"));
    const QVariantList languageOptions =
        settings->property("languageOptions").toList();
    QCOMPARE(languageOptions.size(), 7);
    QCOMPARE(languageOptions.at(0).toMap().value("label").toString(),
             QString::fromUtf8("한국어"));
    QCOMPARE(languageOptions.at(1).toMap().value("label").toString(),
             QStringLiteral("English"));
    QCOMPARE(languageOptions.at(2).toMap().value("label").toString(),
             QString::fromUtf8("日本語"));
    QCOMPARE(languageOptions.at(3).toMap().value("label").toString(),
             QString::fromUtf8("简体中文"));
    QCOMPARE(languageOptions.at(4).toMap().value("label").toString(),
             QString::fromUtf8("繁體中文"));
    QCOMPARE(languageOptions.at(5).toMap().value("label").toString(),
             QString::fromUtf8("ไทย"));
    QCOMPARE(languageOptions.at(6).toMap().value("label").toString(),
             QStringLiteral("Deutsch"));
    QVERIFY(QMetaObject::invokeMethod(
        settings, "previewLanguage",
        Q_ARG(QVariant, QVariant(QStringLiteral("de")))));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("uiLanguage").toString(), QStringLiteral("de"));
    QCOMPARE(fixture.settings.language(), QStringLiteral("ko"));
    QMetaObject::invokeMethod(settings, "discardChanges");
    QCoreApplication::processEvents();
    QCOMPARE(window->property("uiLanguage").toString(), QStringLiteral("ko"));
    QCOMPARE(fixture.settings.language(), QStringLiteral("ko"));

    QMetaObject::invokeMethod(settings, "open");
    settle(window);
    QVERIFY(QMetaObject::invokeMethod(
        settings, "previewLanguage",
        Q_ARG(QVariant, QVariant(QStringLiteral("de")))));
    QCoreApplication::processEvents();
    QMetaObject::invokeMethod(settings, "saveChanges");
    QCoreApplication::processEvents();
    QCOMPARE(window->property("uiLanguage").toString(), QStringLiteral("de"));
    QCOMPARE(window->property("darkMode").toBool(),
             QGuiApplication::styleHints()->colorScheme()
                 == Qt::ColorScheme::Dark);
    QCOMPARE(fixture.settings.language(), QStringLiteral("de"));
    {
        AppSettings reloadedSettings;
        QCOMPARE(reloadedSettings.language(), QStringLiteral("de"));
    }

    QVariant translatedBackendMessage;
    QVERIFY(QMetaObject::invokeMethod(
        window, "localizedBackendMessage",
        Q_RETURN_ARG(QVariant, translatedBackendMessage),
        Q_ARG(QVariant, QVariant(QString::fromUtf8("플래싱 성공")))));
    QCOMPARE(translatedBackendMessage.toString(),
             QStringLiteral("Flashing succeeded"));

    const QList<QPair<QString, QString>> driverStartingTranslations = {
        {QStringLiteral("ko"), QString::fromUtf8("VTC 드라이버 설치 프로그램을 시작하는 중입니다...")},
        {QStringLiteral("en"), QStringLiteral("Starting the VTC driver installer...")},
        {QStringLiteral("ja"), QString::fromUtf8("VTCドライバーインストーラーを起動しています...")},
        {QStringLiteral("zh"), QString::fromUtf8("正在启动VTC驱动程序安装程序...")},
        {QStringLiteral("tw"), QString::fromUtf8("正在啟動VTC驅動程式安裝程式...")},
        {QStringLiteral("th"), QString::fromUtf8("กำลังเริ่มโปรแกรมติดตั้งไดรเวอร์ VTC...")},
        {QStringLiteral("de"), QString::fromUtf8("Das Installationsprogramm für den VTC-Treiber wird gestartet...")}
    };
    const QList<QPair<QString, QString>> driverCanceledTranslations = {
        {QStringLiteral("ko"), QString::fromUtf8("드라이버 설치 관리자 권한 요청을 취소했습니다.")},
        {QStringLiteral("en"), QStringLiteral("The administrator request for driver installation was canceled.")},
        {QStringLiteral("ja"), QString::fromUtf8("ドライバーインストールの管理者権限要求がキャンセルされました。")},
        {QStringLiteral("zh"), QString::fromUtf8("已取消驱动程序安装的管理员权限请求。")},
        {QStringLiteral("tw"), QString::fromUtf8("已取消驅動程式安裝的系統管理員權限要求。")},
        {QStringLiteral("th"), QString::fromUtf8("ยกเลิกคำขอสิทธิ์ผู้ดูแลระบบสำหรับการติดตั้งไดรเวอร์แล้ว")},
        {QStringLiteral("de"), QString::fromUtf8("Die Administratoranfrage für die Treiberinstallation wurde abgebrochen.")}
    };
    const QList<QPair<QString, QString>> resumeDownloadTranslations = {
        {QStringLiteral("ko"), QString::fromUtf8("패키지 다운로드를 재개하는 중입니다...")},
        {QStringLiteral("en"), QStringLiteral("Resuming package download...")},
        {QStringLiteral("ja"), QString::fromUtf8("パッケージのダウンロードを再開しています...")},
        {QStringLiteral("zh"), QString::fromUtf8("正在恢复软件包下载...")},
        {QStringLiteral("tw"), QString::fromUtf8("正在恢復套件下載...")},
        {QStringLiteral("th"), QString::fromUtf8("กำลังดาวน์โหลดแพ็กเกจต่อ...")},
        {QStringLiteral("de"), QString::fromUtf8("Paketdownload wird fortgesetzt...")}
    };
    const auto verifyLocalizedTranslations = [window](
        const QString &sourceMessage,
        const QList<QPair<QString, QString>> &translations) {
        for (const auto &translation : translations) {
            window->setProperty("uiLanguage", translation.first);
            QVariant localizedMessage;
            QVERIFY(QMetaObject::invokeMethod(
                window, "localizedBackendMessage",
                Q_RETURN_ARG(QVariant, localizedMessage),
                Q_ARG(QVariant, QVariant(sourceMessage))));
            QCOMPARE(localizedMessage.toString(), translation.second);
        }
    };
    verifyLocalizedTranslations(
        QString::fromUtf8("VTC 드라이버 설치 프로그램을 시작하는 중입니다..."),
        driverStartingTranslations);
    verifyLocalizedTranslations(
        QString::fromUtf8("드라이버 설치 관리자 권한 요청을 취소했습니다."),
        driverCanceledTranslations);
    verifyLocalizedTranslations(
        QStringLiteral("Resuming package download..."),
        resumeDownloadTranslations);
    window->setProperty("uiLanguage", QStringLiteral("ko"));

    window->setProperty("selectedDeviceIndex", 0);
    QMetaObject::invokeMethod(window, "openCustomImagePage");
    settle(window);
    QQuickItem *area = dropArea(window);
    QVERIFY(area);
    QVERIFY(area->isVisible());

    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    const QString imagePath = temporary.filePath(
        QString::fromUtf8("한글 이미지 #1.FAI"));
    QFile image(imagePath);
    QVERIFY(image.open(QIODevice::WriteOnly));
    QCOMPARE(image.write("drop-test"), qint64(9));
    image.close();
    QVERIFY(dropLocalFile(window, area, imagePath));
    QVERIFY(window->property("customImageIsValid").toBool());

    const QVariantList boards = fixture.catalog.devices();
    const auto boardIndex = [&boards](const QString &deviceId) {
        for (int index = 0; index < boards.size(); ++index) {
            if (boards.at(index).toMap().value(QStringLiteral("device_id"))
                    .toString() == deviceId) {
                return index;
            }
        }
        return -1;
    };

    const int d3Index = boardIndex(QStringLiteral("d3-g"));
    const int vcpIndex = boardIndex(QStringLiteral("vcp-g"));
    const int aiIndex = boardIndex(QStringLiteral("ai-g"));
    QVERIFY(d3Index >= 0);
    QVERIFY(vcpIndex >= 0);
    QVERIFY(aiIndex >= 0);
    QCOMPARE(boards.size(), 3);

    window->setProperty("selectedDeviceIndex", d3Index);
    QMetaObject::invokeMethod(window, "goToMainStep",
                              Q_ARG(QVariant, QVariant(3)));

#ifdef Q_OS_WIN
    QVERIFY(window->property("d3DriverStepEnabled").toBool());
    QCOMPARE(window->property("selectedDeviceFlashStepCount").toInt(), 3);
#else
    QVERIFY(!window->property("d3DriverStepEnabled").toBool());
    QCOMPARE(window->property("selectedDeviceFlashStepCount").toInt(), 2);
#endif

    const int d3BootModeStep = window->property("d3BootModeStep").toInt();
    const int d3FlashStep =
        window->property("selectedDeviceFlashStepCount").toInt();
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(1)));
    QCoreApplication::processEvents();
    auto *driverContent =
        window->findChild<QQuickItem *>("driverPreparationContent");
    QVERIFY(driverContent);
    auto *driverInstallButton =
        window->findChild<QQuickItem *>("driverInstallButton");
    auto *driverDonePromptText =
        window->findChild<QQuickItem *>("driverDonePromptText");
    auto *driverInstallCompleteButton =
        window->findChild<QQuickItem *>("driverInstallCompleteButton");
    QVERIFY(driverInstallButton);
    QVERIFY(driverDonePromptText);
    QVERIFY(driverInstallCompleteButton);
    QVERIFY(driverInstallButton->y() < driverDonePromptText->y());
    QVERIFY(driverDonePromptText->y() < driverInstallCompleteButton->y());
#ifdef Q_OS_WIN
    QVERIFY(driverContent->isVisible());
#else
    QVERIFY(!driverContent->isVisible());
#endif

    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(d3BootModeStep)));
    QCoreApplication::processEvents();
    auto *d3Demo = window->findChild<QQuickItem *>("d3BootModeDemo");
    QVERIFY(d3Demo && d3Demo->isVisible());
    QVERIFY(visibleTextContains(window,
        QStringLiteral("Firmware Download Mode 설정")));
    auto *d3RecognitionContent =
        window->findChild<QQuickItem *>("d3RecognitionContent");
    QVERIFY(d3RecognitionContent && d3RecognitionContent->isVisible());

    window->setProperty("selectedDeviceIndex", vcpIndex);
    QCOMPARE(window->property("selectedDeviceFlashStepCount").toInt(), 2);
    const int vcpFlashStep =
        window->property("selectedDeviceFlashStepCount").toInt();
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(1)));
    QCoreApplication::processEvents();
    auto *vcpDemo = window->findChild<QQuickItem *>("vcpBootModeDemo");
    QVERIFY(vcpDemo && vcpDemo->isVisible());
    auto *vcpPorts = window->findChild<QQuickItem *>("vcpSerialPortBox");
    QVERIFY(vcpPorts && vcpPorts->isVisible());

    window->setProperty("selectedDeviceIndex", aiIndex);
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(2)));
    QCoreApplication::processEvents();
    auto *aiDemo = window->findChild<QQuickItem *>("aiBootModeDemo");
    QVERIFY(aiDemo && aiDemo->isVisible());
    auto *aiPorts = window->findChild<QQuickItem *>("aiSerialPortBox");
    QVERIFY(aiPorts && aiPorts->isVisible());
    QCOMPARE(window->property("selectedDeviceFlashStepCount").toInt(), 3);

    QObject *errorDialog = window->findChild<QObject *>(
        "operationErrorDialog");
    QVERIFY(errorDialog);
    QObject *errorConfirmButton = window->findChild<QObject *>(
        "operationErrorConfirmButton");
    QVERIFY(errorConfirmButton);
    QCOMPARE(errorConfirmButton->property("text").toString(),
             QString::fromUtf8("확인"));
    QObject *errorRetryButton = window->findChild<QObject *>(
        "operationErrorRetryButton");
    QVERIFY(errorRetryButton);
    QObject *errorChecklist = window->findChild<QObject *>(
        "operationErrorChecklist");
    QVERIFY(errorChecklist);
    QObject *recoveryTimer = window->findChild<QObject *>(
        "recoveryStepTimer");
    QVERIFY(recoveryTimer);

    const auto finishRecoveryCountdown = [&]() {
        QVERIFY(QMetaObject::invokeMethod(recoveryTimer, "stop"));
        for (int second = 0; second < 3; ++second) {
            QVERIFY(QMetaObject::invokeMethod(recoveryTimer, "triggered"));
            QCoreApplication::processEvents();
        }
    };

    QVERIFY(QMetaObject::invokeMethod(&fixture.flasher, "aiNetworkRequired"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("currentStep").toInt(), 3);
    QCOMPARE(window->property("flashSetupStep").toInt(), 2);
    QVERIFY(window->property("reusePreparedFlash").toBool());
    QVERIFY(errorDialog->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             QString::fromUtf8(
                 "AI-G와 PC 사이의 TCP 연결을 열지 못했습니다.\n"
                 "1단계에서 이더넷 어댑터와 네트워크 설정을 다시 "
                 "확인하세요."));
    QVERIFY(!errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), 1);
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 0);
    QVERIFY(errorDialog->property("recoveryStepReached").toBool());
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");

    const QString aiConnectionMessage = QString::fromUtf8(
        "AI-G 연결 상태를 확인할 수 없습니다.\n\n"
        "아래 항목을 확인한 후 다시 시도해 주세요.\n\n"
        "1. 보드 전원 연결 상태\n"
        "2. 부트 모드 진입 상태\n"
        "3. AI-G COM 포트 선택 상태");
    QVERIFY(QMetaObject::invokeMethod(&fixture.flasher, "aiBootModeRequired"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("flashSetupStep").toInt(), 1);
    QVERIFY(errorDialog->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             aiConnectionMessage);
    QVERIFY(errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), 2);
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");

    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(vcpFlashStep)));
    QVERIFY(QMetaObject::invokeMethod(
        &fixture.flasher, "aiConnectionRequired"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("flashSetupStep").toInt(), vcpFlashStep);
    QVERIFY(errorDialog->property("visible").toBool());
    QVERIFY(!errorRetryButton->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             aiConnectionMessage);
    QVERIFY(errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), 2);
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");

    const QString aiUsbConnectionMessage = QString::fromUtf8(
        "AI-G 연결 상태를 확인할 수 없습니다.\n\n"
        "아래 항목을 확인한 후 다시 시도해 주세요.\n\n"
        "1. 보드 전원 연결 상태\n"
        "2. FWDN용 USB Type-C 케이블 연결 상태\n"
        "3. 부트 모드 진입 상태\n"
        "4. AI-G COM 포트 선택 상태");
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(vcpFlashStep)));
    QVERIFY(QMetaObject::invokeMethod(
        &fixture.flasher, "aiUsbConnectionRequired"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("flashSetupStep").toInt(), vcpFlashStep);
    QVERIFY(errorDialog->property("visible").toBool());
    QVERIFY(!errorRetryButton->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             aiUsbConnectionMessage);
    QVERIFY(errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), 2);
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");

    window->setProperty("selectedDeviceIndex", vcpIndex);
    const QString vcpConnectionMessage = QString::fromUtf8(
        "VCP-G 연결 상태를 확인할 수 없습니다.\n\n"
        "아래 항목을 확인한 후 다시 시도해 주세요.\n\n"
        "1. 보드 전원 연결 상태\n"
        "2. 보드 연결 상태\n"
        "3. 부트 모드 진입 상태\n"
        "4. VCP-G COM 포트 선택 상태");
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(vcpFlashStep)));
    QVERIFY(QMetaObject::invokeMethod(
        &fixture.flasher, "vcpConnectionRequired"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("flashSetupStep").toInt(), vcpFlashStep);
    QVERIFY(errorDialog->property("visible").toBool());
    QVERIFY(!errorRetryButton->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             vcpConnectionMessage);
    QVERIFY(errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), 1);
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");

    const QString vcpFwdnFailedMessage = QString::fromUtf8(
        "VCP-G FWDN에 실패했습니다.\n\n"
        "연결 상태를 확인한 후 처음부터 다시 진행해 주세요.\n\n"
        "1. 보드 전원 연결 상태\n"
        "2. 보드 연결 상태\n"
        "3. 부트 모드 진입 상태\n"
        "4. VCP-G COM 포트 선택 상태");
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(vcpFlashStep)));
    QVERIFY(QMetaObject::invokeMethod(&fixture.flasher, "vcpFwdnFailed"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("flashSetupStep").toInt(), vcpFlashStep);
    QVERIFY(errorDialog->property("visible").toBool());
    QVERIFY(!errorRetryButton->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             vcpFwdnFailedMessage);
    QVERIFY(errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), 1);
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");

    const QString vcpUsbConnectionMessage = QString::fromUtf8(
        "VCP-G 연결 상태를 확인할 수 없습니다.\n\n"
        "아래 항목을 확인한 후 다시 시도해 주세요.\n\n"
        "1. FWDN용 USB Type-C 케이블 연결 상태");
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(vcpFlashStep)));
    QVERIFY(QMetaObject::invokeMethod(
        &fixture.flasher, "vcpUsbConnectionRequired"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("flashSetupStep").toInt(), vcpFlashStep);
    QVERIFY(errorDialog->property("visible").toBool());
    QVERIFY(!errorRetryButton->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             vcpUsbConnectionMessage);
    QVERIFY(errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), 1);
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");

    window->setProperty("selectedDeviceIndex", d3Index);
    const QString d3ConnectionMessage = QString::fromUtf8(
        "D3-G 연결 상태를 확인할 수 없습니다.\n\n"
        "아래 항목을 확인한 후 다시 시도해 주세요.\n\n"
        "1. 보드 전원 연결 상태\n"
        "2. FWDN용 USB Type-C 케이블 연결 상태\n"
        "3. 부트 모드 진입 상태");
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(d3FlashStep)));
    QVERIFY(QMetaObject::invokeMethod(&fixture.flasher, "d3BootModeRequired"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("flashSetupStep").toInt(), d3FlashStep);
    QVERIFY(errorDialog->property("visible").toBool());
    QVERIFY(!errorRetryButton->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             d3ConnectionMessage);
    QVERIFY(errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), d3BootModeStep);
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");

    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(d3FlashStep)));
    QVERIFY(QMetaObject::invokeMethod(
        &fixture.flasher, "d3ConnectionRequired"));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("flashSetupStep").toInt(), d3FlashStep);
    QVERIFY(errorDialog->property("visible").toBool());
    QVERIFY(!errorRetryButton->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             d3ConnectionMessage);
    QVERIFY(errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), d3BootModeStep);
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");

    // When D3-G leaves USB boot mode while its package is downloading or
    // extracting, packageReady must show the error before changing steps.
    // The prepared package remains reusable, so recovery does not download it
    // again.
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(d3FlashStep)));
    window->setProperty("reusePreparedFlash", false);
    QVERIFY(QMetaObject::invokeMethod(
        window, "handlePreparedDeviceDisconnected",
        Q_ARG(QVariant, QVariant(QStringLiteral("d3-g")))));
    QCoreApplication::processEvents();
    QCOMPARE(window->property("flashSetupStep").toInt(), d3FlashStep);
    QVERIFY(window->property("reusePreparedFlash").toBool());
    QVERIFY(errorDialog->property("visible").toBool());
    QCOMPARE(errorDialog->property("localizedMessage").toString(),
             d3ConnectionMessage);
    QVERIFY(errorChecklist->property("visible").toBool());
    QCOMPARE(errorDialog->property("countdownSeconds").toInt(), 3);
    finishRecoveryCountdown();
    QCOMPARE(window->property("flashSetupStep").toInt(), d3BootModeStep);
    QVERIFY(errorDialog->property("recoveryStepReached").toBool());
    QVERIFY(errorDialog->property("visible").toBool());
    QMetaObject::invokeMethod(errorDialog, "close");
}

void QmlIntegrationTests::liveQmlLoads()
{
    QmlFixture fixture;
    const QString sourcePath = QDir(QStringLiteral(TOPST_SOURCE_DIR))
        .filePath(QStringLiteral("qml/main.qml"));
    fixture.engine.load(QUrl::fromLocalFile(sourcePath));
    QVERIFY(!fixture.engine.rootObjects().isEmpty());
    QVERIFY(qobject_cast<QQuickWindow *>(
        fixture.engine.rootObjects().first()));
}

void QmlIntegrationTests::d3UsbAccessRejectsUnselectedDevice()
{
    SerialPortManager access(nullptr, SerialPortManager::DeviceKind::D3Usb);
    // D3-G monitoring must never start a privileged ACL command.
    QSignalSpy result(&access, &SerialPortManager::accessOperationFinished);
    access.grantSelectedPortAccess();
    QCOMPARE(result.size(), 1);
    QVERIFY(!result.first().at(1).toBool());
    QVERIFY(!access.permissionOperationBusy());
    QVERIFY(!access.temporaryAccessActive());
    access.selectPortAt(-1);
    access.selectPortAt(1000000);
    if (access.ports().isEmpty()) {
        QVERIFY(!access.selectedPortAccessible());
        result.clear();
        access.grantSelectedPortAccess();
        QCOMPARE(result.size(), 1);
        QVERIFY(!result.first().at(1).toBool());
        QVERIFY(!access.permissionOperationBusy());
        QVERIFY(!access.temporaryAccessActive());
    }
    access.releaseTemporaryAccess();
}

void QmlIntegrationTests::d3UsbPermissionGatesFlashing()
{
    QmlFixture fixture;
    DeviceManager d3Device(QString(), {QStringLiteral("d3-g")});
    QQmlComponent mock(&fixture.engine);
    mock.setData(R"(
        import QtQml
        QtObject {
            property bool permissionSetupSupported: true
            property bool selectedPortAccessible: false
            property bool permissionOperationBusy: false
            property string selectedPortNumber: "/dev/bus/usb/001/010"
            property var ports: [{}]
            property string errorString: ""
            signal accessOperationFinished(string operation, bool success, string details)
            function refresh() {}
            function releaseTemporaryAccess() {}
            function grantSelectedPortAccess() {}
        }
    )", QUrl());
    QScopedPointer<QObject> access(mock.create());
    QVERIFY2(access, qPrintable(mock.errorString()));
    fixture.engine.rootContext()->setContextProperty("D3UsbAccess", access.data());
    fixture.engine.rootContext()->setContextProperty("DeviceManager", &d3Device);
    fixture.engine.load(QUrl(QStringLiteral("qrc:/qt/qml/TopstTest/qml/main.qml")));
    QVERIFY(!fixture.engine.rootObjects().isEmpty());
    auto *window = qobject_cast<QQuickWindow *>(fixture.engine.rootObjects().first());
    QVERIFY(window);
    const auto boards = fixture.catalog.devices();
    for (int i = 0; i < boards.size(); ++i) {
        if (boards.at(i).toMap().value("device_id").toString() == "d3-g")
            window->setProperty("selectedDeviceIndex", i);
    }
    QMetaObject::invokeMethod(window, "goToMainStep", Q_ARG(QVariant, QVariant(3)));
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
        Q_ARG(QVariant, window->property("d3BootModeStep")));
    settle(window);
    auto *grant = window->findChild<QQuickItem *>("d3PermissionButton");
    auto *flash = window->findChild<QQuickItem *>("d3FlashButton");
    QVERIFY(!grant);
    QVERIFY(flash);
    auto *hint = window->findChild<QQuickItem *>("d3AccessHint");
    QVERIFY(hint && hint->isVisible());
    QVERIFY(!flash->isEnabled());
    auto *box = window->findChild<QQuickItem *>("d3RecognitionContent");
    auto *check = window->findChild<QQuickItem *>("d3CheckAgainButton");
    QVERIFY(box && check);
    for (const QString &language : {QStringLiteral("ko"), QStringLiteral("en"),
             QStringLiteral("ja"), QStringLiteral("zh"), QStringLiteral("tw"),
             QStringLiteral("th"), QStringLiteral("de")}) {
        window->setProperty("uiLanguage", language);
        settle(window);
        for (auto *button : {check, flash}) {
            const QPointF topLeft = button->mapToItem(box, QPointF(0, 0));
            QVERIFY2(topLeft.x() >= 0 && topLeft.y() >= 0,
                     qPrintable(language + " button starts outside box"));
            QVERIFY2(topLeft.x() + button->width() <= box->width() + 0.5
                     && topLeft.y() + button->height() <= box->height() + 0.5,
                     qPrintable(language + " button extends outside box"));
        }
    }
    // A disconnected or ambiguous device selection must never enable flashing.
    access->setProperty("selectedPortNumber", QString());
    access->setProperty("ports", QVariantList{});
    QCoreApplication::processEvents();
    QVERIFY(!flash->isEnabled());
    QVERIFY(!hint->isVisible());
    access->setProperty("ports", QVariantList{QVariantMap{}, QVariantMap{}});
    QCoreApplication::processEvents();
    QVERIFY(!flash->isEnabled());
    QVERIFY(visibleTextContains(window, QStringLiteral("D3-G")));
    // udev re-enumeration changes the node; the monitor must accept its new ACL.
    access->setProperty("ports", QVariantList{QVariantMap{}});
    access->setProperty("selectedPortNumber", QStringLiteral("/dev/bus/usb/001/011"));
    QCoreApplication::processEvents();
    QVERIFY(!flash->isEnabled());
    QVERIFY(hint->isVisible());
    access->setProperty("selectedPortAccessible", true);
    QCoreApplication::processEvents();
    QVERIFY(!hint->isVisible());
    QVERIFY(flash->isEnabled());
    access->setProperty("permissionOperationBusy", true);
    QCoreApplication::processEvents();
    QVERIFY(!flash->isEnabled());
    access->setProperty("permissionOperationBusy", false);
    access->setProperty("selectedPortAccessible", false);
    access->setProperty("permissionSetupSupported", false);
    QCoreApplication::processEvents();
    QVERIFY(!hint->isVisible());
    QVERIFY(flash->isEnabled());
    // Destroy the root before the context objects referenced by its bindings.
    fixture.engine.clearComponentCache();
    delete window;
}

void QmlIntegrationTests::serialPermissionButtons_data()
{
    QTest::addColumn<QString>("deviceId");
    QTest::addColumn<QString>("buttonName");
    QTest::newRow("AI-G") << QStringLiteral("ai-g") << QStringLiteral("aiPermissionButton");
    QTest::newRow("VCP-G") << QStringLiteral("vcp-g") << QStringLiteral("vcpPermissionButton");
}

void QmlIntegrationTests::serialPermissionButtons()
{
    QFETCH(QString, deviceId);
    QFETCH(QString, buttonName);
    QmlFixture fixture;
    DeviceManager devices(QString(), {deviceId});
    QQmlComponent mock(&fixture.engine);
    mock.setData(R"(
        import QtQml
        QtObject {
            property bool permissionSetupSupported: true
            property bool selectedPortAccessible: false
            property bool permissionOperationBusy: false
            property bool temporaryAccessActive: false
            property int selectedPortPosition: 0
            property string selectedPortNumber: "/dev/ttyUSB0"
            property var ports: [{ label: "Test serial", number: "/dev/ttyUSB0" }]
            property string errorString: ""
            property int grants: 0
            property int releases: 0
            signal accessOperationFinished(string operation, bool success, string details)
            function refresh() {}
            function selectPortAt(position) { selectedPortPosition = position; }
            function grantSelectedPortAccess() {
                grants++;
                selectedPortAccessible = true;
                temporaryAccessActive = true;
            }
            function releaseTemporaryAccess() {
                releases++;
                selectedPortAccessible = false;
                temporaryAccessActive = false;
            }
        }
    )", QUrl());
    QScopedPointer<QObject> access(mock.create());
    QVERIFY2(access, qPrintable(mock.errorString()));
    fixture.engine.rootContext()->setContextProperty("SerialPortManager", access.data());
    fixture.engine.rootContext()->setContextProperty("DeviceManager", &devices);
    fixture.engine.load(QUrl(QStringLiteral("qrc:/qt/qml/TopstTest/qml/main.qml")));
    QVERIFY(!fixture.engine.rootObjects().isEmpty());
    auto *window = qobject_cast<QQuickWindow *>(fixture.engine.rootObjects().first());
    QVERIFY(window);
    const auto boards = fixture.catalog.devices();
    for (int i = 0; i < boards.size(); ++i) {
        if (boards.at(i).toMap().value("device_id").toString() == deviceId)
            window->setProperty("selectedDeviceIndex", i);
    }
    QMetaObject::invokeMethod(window, "goToMainStep", Q_ARG(QVariant, QVariant(3)));
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
        Q_ARG(QVariant, QVariant(deviceId == "ai-g" ? 2 : 1)));
    settle(window);
    auto *button = window->findChild<QQuickItem *>(buttonName);
    QVERIFY(button && button->isVisible() && button->isEnabled());
    access->setProperty("permissionOperationBusy", true);
    QCoreApplication::processEvents();
    QVERIFY(!button->isEnabled());
    access->setProperty("permissionOperationBusy", false);
    QCoreApplication::processEvents();
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QCoreApplication::processEvents();
    QCOMPARE(access->property("grants").toInt(), 1);
    QVERIFY(access->property("temporaryAccessActive").toBool());
    QVERIFY(!button->isVisible());
    QMetaObject::invokeMethod(window, "goToMainStep", Q_ARG(QVariant, QVariant(2)));
    QCoreApplication::processEvents();
    QCOMPARE(access->property("releases").toInt(), 1);
    QVERIFY(!access->property("temporaryAccessActive").toBool());
    delete window;
}

QTEST_MAIN(QmlIntegrationTests)
#include "qml-integration-tests.moc"
