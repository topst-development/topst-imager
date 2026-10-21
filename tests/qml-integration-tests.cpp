#include <QtTest>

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
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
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
    void initTestCase();
    void packagedQmlWorkflow();
    void liveQmlLoads();
};

void QmlIntegrationTests::initTestCase()
{
    QCoreApplication::setApplicationName(QStringLiteral("TOPST Imager Tests"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));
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
    QCOMPARE(window->title(), QStringLiteral("TOPST Imager v1.0.0"));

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

    window->setProperty("uiLanguage", QStringLiteral("ko"));
    QCoreApplication::processEvents();

    QObject *settings = window->findChild<QObject *>("settingsPopup");
    QVERIFY(settings);
    QMetaObject::invokeMethod(settings, "open");
    settle(window);
    QObject *themeSelectBox = settings->findChild<QObject *>(
        "settingsThemeSelectBox");
    QObject *languageSelectBox = settings->findChild<QObject *>(
        "settingsLanguageSelectBox");
    QVERIFY(themeSelectBox);
    QVERIFY(languageSelectBox);
    QCOMPARE(settings->property("themeOptions").toList().size(), 2);
    QCOMPARE(settings->property("englishLanguageLabel").toString(),
             QString::fromUtf8("영어"));
    QCOMPARE(settings->property("japaneseLanguageLabel").toString(),
             QString::fromUtf8("일본어"));
    QCOMPARE(settings->property("chineseLanguageLabel").toString(),
             QString::fromUtf8("중국어"));
    QCOMPARE(settings->property("taiwaneseLanguageLabel").toString(),
             QStringLiteral("TW"));
    QCOMPARE(settings->property("languageOptions").toList().size(), 5);
    settings->setProperty("pendingLanguage", QStringLiteral("tw"));
    settings->setProperty("pendingDarkMode", true);
    QMetaObject::invokeMethod(settings, "saveChanges");
    QCoreApplication::processEvents();
    QCOMPARE(window->property("uiLanguage").toString(), QStringLiteral("tw"));
    QCOMPARE(window->property("darkMode").toBool(), true);
    QCOMPARE(fixture.settings.language(), QStringLiteral("tw"));
    QCOMPARE(fixture.settings.darkMode(), true);
    {
        AppSettings reloadedSettings;
        QCOMPARE(reloadedSettings.language(), QStringLiteral("tw"));
        QCOMPARE(reloadedSettings.darkMode(), true);
    }

    QVariant translatedBackendMessage;
    QVERIFY(QMetaObject::invokeMethod(
        window, "localizedBackendMessage",
        Q_RETURN_ARG(QVariant, translatedBackendMessage),
        Q_ARG(QVariant, QVariant(QString::fromUtf8("플래싱 성공")))));
    QCOMPARE(translatedBackendMessage.toString(),
             QStringLiteral("Flashing succeeded"));
    window->setProperty("uiLanguage", QStringLiteral("ko"));
    window->setProperty("darkMode", false);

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
    QCOMPARE(window->property("selectedDeviceFlashStepCount").toInt(), 4);
#else
    QVERIFY(!window->property("d3DriverStepEnabled").toBool());
    QCOMPARE(window->property("selectedDeviceFlashStepCount").toInt(), 3);
#endif

    const int d3BootModeStep = window->property("d3BootModeStep").toInt();
    const int d3DetectionStep = window->property("d3DetectionStep").toInt();
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(1)));
    QCoreApplication::processEvents();
    auto *driverContent =
        window->findChild<QQuickItem *>("driverPreparationContent");
    QVERIFY(driverContent);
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

    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(d3DetectionStep)));
    QCoreApplication::processEvents();
    auto *recognitionContent =
        window->findChild<QQuickItem *>("recognitionContent");
    QVERIFY(recognitionContent && recognitionContent->isVisible());

    window->setProperty("selectedDeviceIndex", vcpIndex);
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(2)));
    QCoreApplication::processEvents();
    auto *vcpPorts = window->findChild<QQuickItem *>("vcpSerialPortBox");
    QVERIFY(vcpPorts && vcpPorts->isVisible());

    window->setProperty("selectedDeviceIndex", aiIndex);
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(2)));
    QCoreApplication::processEvents();
    auto *aiDemo = window->findChild<QQuickItem *>("aiBootModeDemo");
    QVERIFY(aiDemo && aiDemo->isVisible());
    QMetaObject::invokeMethod(window, "goToFlashSetupStep",
                              Q_ARG(QVariant, QVariant(3)));
    QCoreApplication::processEvents();
    auto *aiPorts = window->findChild<QQuickItem *>("aiSerialPortBox");
    QVERIFY(aiPorts && aiPorts->isVisible());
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

QTEST_MAIN(QmlIntegrationTests)
#include "qml-integration-tests.moc"
