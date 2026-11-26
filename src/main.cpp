// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QFileInfo>
#include <QDir>
#include <QIcon>
#include <QImageReader>
#include <QFileSystemWatcher>
#include <QTimer>
#include <QDebug>

#include "AppVersion.h"
#include "FwdnManager.h"
#include "OsCatalog.h"
#include "device/DeviceManager.h"
#include "device/SerialPortManager.h"
#include "driver/DriverInstaller.h"
#include "local/LocalImageManager.h"
#include "logging/AppLogger.h"
#include "network/AiNetworkManager.h"
#include "package/PackageManager.h"
#include "settings/AppSettings.h"
#include "support/AppSupport.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("TOPST Imager"));
    // Windows appends a non-empty display name to every window title.
    // Keep it empty so the QML title is shown exactly once.
    QGuiApplication::setApplicationDisplayName(QString());
    QCoreApplication::setApplicationVersion(
        QStringLiteral(TOPST_IMAGER_VERSION));
    QCoreApplication::setOrganizationName(QStringLiteral("Telechips"));
    AppLogger::initialize();
    qInfo().noquote()
        << QStringLiteral("TOPST Imager %1 started. Log file: %2")
               .arg(QCoreApplication::applicationVersion(),
                    AppLogger::currentLogFilePath());
    // Board PNGs need about 308 MiB while Qt decodes them before scaling.
    QImageReader::setAllocationLimit(384);
    app.setWindowIcon(QIcon(":/images/topstlogo.ico"));

    const QStringList arguments = app.arguments();
    int liveOption = -1;
    int catalogUrlOption = -1;
    QStringList simulatedDeviceIds;
    QString liveQmlFile;
    QString catalogFile;
    QString deviceMappingFile;

#ifdef TOPST_ENABLE_DEVELOPER_OPTIONS
    liveOption = arguments.indexOf("--live-qml");
    const int catalogOption = arguments.indexOf("--os-list");
    const int deviceMapOption = arguments.indexOf("--device-map");
    catalogUrlOption = arguments.indexOf("--catalog-url");

    for (int i = 0; i + 1 < arguments.size(); ++i) {
        if (arguments.at(i) == QStringLiteral("--simulate-device"))
            simulatedDeviceIds.append(arguments.at(i + 1));
    }

    if (liveOption >= 0) {
        const QString source = liveOption + 1 < arguments.size()
            ? arguments.at(liveOption + 1)
            : QStringLiteral("qml/main.qml");
        liveQmlFile = QFileInfo(source).absoluteFilePath();
    }

    if (catalogOption >= 0 && catalogOption + 1 < arguments.size()) {
        catalogFile = QFileInfo(arguments.at(catalogOption + 1)).absoluteFilePath();
    } else if (!liveQmlFile.isEmpty()) {
        QDir projectDirectory(QFileInfo(liveQmlFile).absolutePath());
        projectDirectory.cdUp();
        catalogFile = projectDirectory.absoluteFilePath(
            QStringLiteral("data/os-list.json"));
    }

    if (deviceMapOption >= 0 && deviceMapOption + 1 < arguments.size()) {
        deviceMappingFile =
            QFileInfo(arguments.at(deviceMapOption + 1)).absoluteFilePath();
    } else if (!liveQmlFile.isEmpty()) {
        QDir projectDirectory(QFileInfo(liveQmlFile).absolutePath());
        projectDirectory.cdUp();
        deviceMappingFile = projectDirectory.absoluteFilePath(
            QStringLiteral("data/device-hardware.json"));
    }
#else
    const QStringList blockedOptions = {
        QStringLiteral("--live-qml"),
        QStringLiteral("--simulate-device"),
        QStringLiteral("--catalog-url"),
        QStringLiteral("--os-list"),
        QStringLiteral("--device-map")
    };
    for (const QString &option : blockedOptions) {
        if (arguments.contains(option)) {
            qCritical().noquote()
                << QStringLiteral(
                       "Developer option is disabled in this build: %1")
                       .arg(option);
            return -1;
        }
    }
#endif

    FwdnManager fwdnManager;
    OsCatalog osCatalog(catalogFile);
    DeviceManager deviceManager(deviceMappingFile, simulatedDeviceIds);
    SerialPortManager serialPortManager;
    SerialPortManager d3UsbAccess(nullptr, SerialPortManager::DeviceKind::D3Usb);
    DriverInstaller driverInstaller;
    LocalImageManager localImageManager;
    AiNetworkManager aiNetworkManager;
    PackageManager packageManager;
    AppSettings appSettings;
    AppSupport appSupport;

    // Locals are destroyed in reverse order: tear down QML bindings before
    // any of the C++ objects exposed through the root context are destroyed.
    QQmlApplicationEngine engine;

    QObject::connect(
        &fwdnManager, &FwdnManager::flashingFinished,
        &packageManager, [&packageManager](bool success, const QString &) {
            if (success)
                packageManager.cleanupPreparedPackage();
        });
    QObject::connect(
        &fwdnManager, &FwdnManager::flashingCanceled,
        &packageManager, &PackageManager::cleanupPreparedPackage);
    // All boards retain access for the full FWDN queue and release it on
    // the same terminal signals. D3-G uses USB ACLs; AI-G/VCP-G use serial ACLs.
    for (SerialPortManager *access : {&serialPortManager, &d3UsbAccess}) {
        QObject::connect(&fwdnManager, &FwdnManager::flashingFinished,
                         access, [access](bool, const QString &) {
            access->releaseTemporaryAccess();
        });
        QObject::connect(&fwdnManager, &FwdnManager::flashingCanceled,
                         access, &SerialPortManager::releaseTemporaryAccess);
    }
#ifdef TOPST_ENABLE_DEVELOPER_OPTIONS
    if (catalogUrlOption >= 0
        && catalogUrlOption + 1 < arguments.size()) {
        const QString catalogUrl = arguments.at(catalogUrlOption + 1);
        QTimer::singleShot(0, &osCatalog, [&osCatalog, catalogUrl]() {
            osCatalog.refreshFromServer(catalogUrl);
        });
    }
#endif

    // QML에서 "Flasher"라는 이름으로 이 객체에 접근할 수 있도록 바인딩
    engine.rootContext()->setContextProperty("Flasher", &fwdnManager);
    engine.rootContext()->setContextProperty("OsCatalog", &osCatalog);
    engine.rootContext()->setContextProperty(
        "DeviceManager", &deviceManager);
    engine.rootContext()->setContextProperty(
        "SerialPortManager", &serialPortManager);
    engine.rootContext()->setContextProperty("D3UsbAccess", &d3UsbAccess);
    engine.rootContext()->setContextProperty(
        "DriverInstaller", &driverInstaller);
    engine.rootContext()->setContextProperty(
        "LocalImageManager", &localImageManager);
    engine.rootContext()->setContextProperty(
        "AiNetworkManager", &aiNetworkManager);
    engine.rootContext()->setContextProperty(
        "PackageManager", &packageManager);
    engine.rootContext()->setContextProperty(
        "AppSettings", &appSettings);
    engine.rootContext()->setContextProperty(
        "AppSupport", &appSupport);

#ifdef TOPST_ENABLE_DEVELOPER_OPTIONS
    if (liveOption >= 0) {
        if (!QFileInfo::exists(liveQmlFile)) {
            qWarning() << "Live QML file not found:" << liveQmlFile;
            return -1;
        }

        QFileSystemWatcher watcher;
        watcher.addPath(QFileInfo(liveQmlFile).absolutePath());
        watcher.addPath(liveQmlFile);

        QTimer reloadTimer;
        reloadTimer.setSingleShot(true);
        reloadTimer.setInterval(150);

        const auto reload = [&]() {
            if (!QFileInfo::exists(liveQmlFile))
                return;
            if (!watcher.files().contains(liveQmlFile))
                watcher.addPath(liveQmlFile);
            const auto roots = engine.rootObjects();
            for (QObject *root : roots)
                delete root;
            engine.clearComponentCache();
            engine.load(QUrl::fromLocalFile(liveQmlFile));
        };

        QObject::connect(&watcher, &QFileSystemWatcher::fileChanged,
                         &reloadTimer, qOverload<>(&QTimer::start));
        QObject::connect(&watcher, &QFileSystemWatcher::directoryChanged,
                         &reloadTimer, qOverload<>(&QTimer::start));
        QObject::connect(&reloadTimer, &QTimer::timeout, &app, reload);

        reload();
        return app.exec();
    }
#endif

    const QUrl mainQmlUrl(
        QStringLiteral("qrc:/qt/qml/Topst/qml/main.qml"));

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [mainQmlUrl](QObject *obj, const QUrl &objUrl) {
        if (!obj && mainQmlUrl == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);

    engine.load(mainQmlUrl);

    return app.exec();
}
