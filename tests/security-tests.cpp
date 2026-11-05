// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include <QtTest>

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QLockFile>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTemporaryDir>

#include "src/package/PackageManager.h"
#include "src/fwdn/FwdnToolResolver.h"
#include "src/security/CatalogValidator.h"
#include "src/security/TrustedUrlPolicy.h"

class SecurityTests : public QObject
{
    Q_OBJECT

private slots:
    void trustedUrlPolicy();
    void remoteCatalogRequiresTrustedUrl();
    void stalePackageDirectoriesAreRecovered();
    void insufficientDiskSpaceStopsBeforeDownload();
    void fwdnUsesBundledExecutableAndExpectedSupportFiles();
};

void SecurityTests::trustedUrlPolicy()
{
    QVERIFY(TrustedUrlPolicy::isAllowedPackageUrl(QUrl(
        QStringLiteral("https://topst-downloads.s3.ap-northeast-2.amazonaws.com/Yocto/image.zip"))));
    QVERIFY(!TrustedUrlPolicy::isAllowedPackageUrl(QUrl(
        QStringLiteral("https://example.com/image.zip"))));
    QVERIFY(!TrustedUrlPolicy::isAllowedPackageUrl(QUrl(
        QStringLiteral("https://topst-downloads.s3.ap-northeast-2.amazonaws.com.evil.example/image.zip"))));
}

void SecurityTests::remoteCatalogRequiresTrustedUrl()
{
    const auto devicesFrom = [](const QByteArray &json) {
        return QJsonDocument::fromJson(json).object()
            .value(QStringLiteral("devices")).toArray();
    };
    QString error;
    const QByteArray untrusted = QByteArrayLiteral(R"json(
        {"devices":[{"categories":[{"os_list":[{
          "os_id":"untrusted","download_url":"https://example.com/image.zip"
        }]}]}]}
    )json");
    QVERIFY(!CatalogValidator::validateTrustedPackages(
        devicesFrom(untrusted), &error));
    QVERIFY(error.contains(QStringLiteral("not trusted")));

    const QByteArray trusted = QByteArrayLiteral(R"json(
        {"devices":[{"categories":[{"os_list":[{
          "os_id":"trusted",
          "download_url":"https://topst-downloads.s3.ap-northeast-2.amazonaws.com/Yocto/image.zip"
        }]}]}]}
    )json");
    QVERIFY(CatalogValidator::validateTrustedPackages(
        devicesFrom(trusted), &error));
}

void SecurityTests::stalePackageDirectoriesAreRecovered()
{
    const QString tempRoot = QStandardPaths::writableLocation(
        QStandardPaths::TempLocation);
    QTemporaryDir stale(QDir(tempRoot).filePath(
        QStringLiteral("TopstImager-stale-test-XXXXXX")));
    QVERIFY(stale.isValid());
    stale.setAutoRemove(false);
    const QString stalePath = stale.path();
    const QString staleLockPath = QDir(stalePath).filePath(
        QStringLiteral(".topst-imager.lock"));
    {
        QLockFile seedLock(staleLockPath);
        seedLock.setStaleLockTime(0);
        QVERIFY(seedLock.tryLock(0));
        QFile lockFile(staleLockPath);
        QVERIFY(lockFile.open(QIODevice::ReadOnly));
        QByteArray contents = lockFile.readAll();
        lockFile.close();
        seedLock.unlock();
        const qsizetype lineEnd = contents.indexOf('\n');
        QVERIFY(lineEnd > 0);
        contents.replace(0, lineEnd, QByteArrayLiteral("2147483647"));
        QVERIFY(lockFile.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QCOMPARE(lockFile.write(contents), contents.size());
    }

    QTemporaryDir active(QDir(tempRoot).filePath(
        QStringLiteral("TopstImager-active-test-XXXXXX")));
    QVERIFY(active.isValid());
    active.setAutoRemove(false);
    const QString activePath = active.path();
    QLockFile activeLock(QDir(activePath).filePath(
        QStringLiteral(".topst-imager.lock")));
    activeLock.setStaleLockTime(0);
    QVERIFY(activeLock.tryLock(0));

    PackageManager manager;
    QVERIFY(!QDir(stalePath).exists());
    QVERIFY(QDir(activePath).exists());

    activeLock.unlock();
    QVERIFY(QDir(activePath).removeRecursively());
}

void SecurityTests::insufficientDiskSpaceStopsBeforeDownload()
{
    const QString tempRoot = QStandardPaths::writableLocation(
        QStandardPaths::TempLocation);
    QStorageInfo storage(tempRoot);
    storage.refresh();
    if (!storage.isValid() || !storage.isReady())
        QSKIP("Temporary storage information is unavailable.");

    PackageManager manager;
    QSignalSpy failed(&manager, &PackageManager::preparationFailed);
    QVariantMap package;
    package.insert(QStringLiteral("download_url"), QStringLiteral(
        "https://topst-downloads.s3.ap-northeast-2.amazonaws.com/Yocto/oversized.zip"));
    package.insert(QStringLiteral("image_file"),
                   QStringLiteral("oversized.fai"));
    package.insert(QStringLiteral("download_size"),
                   storage.bytesAvailable() + 1);
    package.insert(QStringLiteral("extract_size"), 0);

    manager.preparePackage(QStringLiteral("ai-g"), package);

    QCOMPARE(failed.count(), 1);
    QVERIFY(!manager.busy());
    QVERIFY(!manager.canRetry());
    QVERIFY(failed.takeFirst().at(0).toString().contains(
        QStringLiteral("저장 공간이 부족")));
}

void SecurityTests::fwdnUsesBundledExecutableAndExpectedSupportFiles()
{
    QTemporaryDir application;
    QTemporaryDir package;
    QTemporaryDir customImages;
    QVERIFY(application.isValid());
    QVERIFY(package.isValid());
    QVERIFY(customImages.isValid());

    const FwdnToolDefinition ai =
        FwdnToolResolver::definitionForDevice(QStringLiteral("ai-g"));
    QVERIFY(ai.isValid());

    const QString toolDirectory = FwdnToolResolver::bundledToolDirectory(
        QStringLiteral("ai-g"), application.path());
    QVERIFY(QDir().mkpath(QDir(toolDirectory).filePath(
        QStringLiteral("boot-firmware"))));
    for (const QString &file : ai.supportFiles) {
        QFile supportFile(QDir(toolDirectory).filePath(file));
        QVERIFY(supportFile.open(QIODevice::WriteOnly));
    }
    QCOMPARE(FwdnToolResolver::bundledExecutable(
                 QStringLiteral("ai-g"), application.path()),
             QDir(toolDirectory).filePath(ai.executableName));

    const QString packageImageDirectory = QDir(package.path()).filePath(
        QStringLiteral("release"));
    QVERIFY(QDir().mkpath(QDir(packageImageDirectory).filePath(
        QStringLiteral("boot-firmware"))));
    const QString packageImage = QDir(packageImageDirectory).filePath(
        QStringLiteral("output_aig.fai"));
    QFile image(packageImage);
    QVERIFY(image.open(QIODevice::WriteOnly));
    image.close();
    for (const QString &file : ai.supportFiles) {
        QFile supportFile(QDir(packageImageDirectory).filePath(file));
        QVERIFY(supportFile.open(QIODevice::WriteOnly));
    }
    QCOMPARE(FwdnToolResolver::resolveSupportDirectory(
                 ai, package.path(), packageImage),
             QFileInfo(packageImageDirectory).canonicalFilePath());

    const QString customImage = QDir(customImages.path()).filePath(
        QStringLiteral("custom.fai"));
    QFile custom(customImage);
    QVERIFY(custom.open(QIODevice::WriteOnly));
    custom.close();
    QFile decoyExecutable(QDir(customImages.path()).filePath(
        ai.executableName));
    QVERIFY(decoyExecutable.open(QIODevice::WriteOnly));
    decoyExecutable.close();
    QCOMPARE(FwdnToolResolver::resolveSupportDirectory(
                 ai, toolDirectory, customImage),
             QFileInfo(toolDirectory).canonicalFilePath());
}

QTEST_GUILESS_MAIN(SecurityTests)
#include "security-tests.moc"
