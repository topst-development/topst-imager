// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include <QtTest>

#include "src/fwdn/FwdnOutputParser.h"

class FwdnOutputParserTests : public QObject
{
    Q_OBJECT

private slots:
    void standardWriteIgnoresPreparationProgress();
    void standardWriteHandlesSplitMarker();
    void vcpWriteUsesOnlySelectedImageSize();
    void byteRatioFallbackReportsRealProgress();
    void detectsAiRecoveryMessages();
};

void FwdnOutputParserTests::standardWriteIgnoresPreparationProgress()
{
    FwdnOutputParser parser;
    parser.begin(FwdnOutputParser::Mode::Standard, 400210592);
    QVERIFY(!parser.feed(QStringLiteral("100%[||||] 100/100")));
    const auto progress = parser.feed(QStringLiteral(
        "[main:121] Start Write\r  4%[|] 17950768/400210592"));
    QVERIFY(progress);
    QCOMPARE(*progress, 4);
}

void FwdnOutputParserTests::standardWriteHandlesSplitMarker()
{
    FwdnOutputParser parser;
    parser.begin(FwdnOutputParser::Mode::Standard, 100);
    QVERIFY(!parser.feed(QStringLiteral("Start Wr")));
    const auto progress = parser.feed(QStringLiteral("ite\r25%[||||] 25/100"));
    QVERIFY(progress);
    QCOMPARE(*progress, 25);
}

void FwdnOutputParserTests::vcpWriteUsesOnlySelectedImageSize()
{
    FwdnOutputParser parser;
    parser.begin(FwdnOutputParser::Mode::Vcp, 9);
    QVERIFY(!parser.feed(QStringLiteral("100%[||||] 43136/43136\r")));
    QVERIFY(!parser.feed(QStringLiteral("44%[||||] 4/")));
    const auto progress = parser.feed(QStringLiteral("9\r"));
    QVERIFY(progress);
    QCOMPARE(*progress, 44);
}

void FwdnOutputParserTests::byteRatioFallbackReportsRealProgress()
{
    FwdnOutputParser parser;
    parser.begin(FwdnOutputParser::Mode::Standard, 400);
    const auto progress = parser.feed(QStringLiteral(
        "Start Write\r100/400"));
    QVERIFY(progress);
    QCOMPARE(*progress, 25);
}

void FwdnOutputParserTests::detectsAiRecoveryMessages()
{
    QVERIFY(FwdnOutputParser::indicatesAiBootModeRequired(
        QStringLiteral(
            "[ProtocolCB::StartNDFWDN:120] Waiting for SYNC Response(2)")));
    QVERIFY(FwdnOutputParser::indicatesAiBootModeRequired(
        QStringLiteral("waiting  for SYNC response ( 2 )")));
    QVERIFY(!FwdnOutputParser::indicatesAiBootModeRequired(
        QStringLiteral("Waiting for SYNC Response(1)")));

    QVERIFY(FwdnOutputParser::indicatesAiNetworkRequired(
        QStringLiteral("[Network] TCP Socket Open Fail")));
    QVERIFY(FwdnOutputParser::indicatesAiNetworkRequired(
        QStringLiteral("tcp   socket open fail")));
    QVERIFY(!FwdnOutputParser::indicatesAiNetworkRequired(
        QStringLiteral("TCP Socket Open Success")));

    QVERIFY(FwdnOutputParser::indicatesAiConnectionRequired(
        QStringLiteral(
            "[CTCPPort::ReadDataTimeout:154] TCP recv() error!(10054)\n"
            "[ProtocolCB::PRecvData:45] [TCP]Failed recv data(16 / 16)")));
    QVERIFY(FwdnOutputParser::indicatesAiConnectionRequired(
        QStringLiteral("[TCP] Failed recv data (16 / 16)")));
    QVERIFY(FwdnOutputParser::indicatesAiUsbConnectionRequired(
        QStringLiteral("Failed open port")));
    QVERIFY(FwdnOutputParser::indicatesAiUsbConnectionRequired(
        QStringLiteral("Failed to open USB Port")));
    QVERIFY(!FwdnOutputParser::indicatesAiConnectionRequired(
        QStringLiteral("Failed open port")));
    QVERIFY(!FwdnOutputParser::indicatesAiConnectionRequired(
        QStringLiteral("TCP recv() success")));

    QVERIFY(FwdnOutputParser::indicatesD3BootModeRequired(
        QStringLiteral("[FWDN_V8::OpenPort:44] Failed to open USB Port")));
    QVERIFY(FwdnOutputParser::indicatesD3BootModeRequired(
        QStringLiteral("Please re-connect or reboot the device.")));
    QVERIFY(FwdnOutputParser::indicatesD3BootModeRequired(
        QStringLiteral(
            "[FWDN_V8::CheckMandatoryFiles:319] FWDN Firmware must be loaded\n"
            "[FWDN_V8::CheckMandatoryFiles:320] Please check --fwdn option\n"
            "[FWDN_V8::ConnectUSBAndLoadFWDNRom:258] "
            "You need to check mandatory files")));
    QVERIFY(FwdnOutputParser::indicatesD3ConnectionRequired(
        QStringLiteral(
            "[main:141] Failed write command\n"
            "[main:158] Failed FWDN")));
    QVERIFY(!FwdnOutputParser::indicatesD3BootModeRequired(
        QStringLiteral(
            "[main:141] Failed write command\n"
            "[main:158] Failed FWDN")));
    QVERIFY(!FwdnOutputParser::indicatesD3BootModeRequired(
        QStringLiteral("USB Port opened successfully")));

    QVERIFY(FwdnOutputParser::indicatesVcpConnectionRequired(
        QStringLiteral(
            "[ProtocolCB::StartVCPFWDN:57] "
            "Please reset target board and retry fwdn")));
    QVERIFY(!FwdnOutputParser::indicatesVcpConnectionRequired(
        QStringLiteral("VCP FWDN started successfully")));

    QVERIFY(FwdnOutputParser::indicatesVcpFwdnFailure(
        QStringLiteral(
            "Failed to write in eFlash\n"
            "[main:140] Failed FWDN")));
    QVERIFY(!FwdnOutputParser::indicatesVcpFwdnFailure(
        QStringLiteral("eFlash write completed")));

    const QString vcpUsbFailure = QStringLiteral(
        "[FWDNWindowsUART::SendData:163] GetLastError : 22\n"
        "[FWDNWindowsUART::SendData:166] Failed send data(0 / 4)");
    QVERIFY(FwdnOutputParser::indicatesVcpUsbConnectionRequired(
        vcpUsbFailure));
    QVERIFY(!FwdnOutputParser::indicatesVcpUsbConnectionRequired(
        QStringLiteral(
            "[FWDNWindowsUART::SendData:163] GetLastError : 21\n"
            "[FWDNWindowsUART::SendData:166] Failed send data(0 / 4)")));
    QVERIFY(FwdnOutputParser::indicatesVcpUsbConnectionRequired(
        QStringLiteral(
            "[FWDNWindowsUART::SendData:163] GetLastError : 22")));
    QVERIFY(!FwdnOutputParser::indicatesVcpUsbConnectionRequired(
        QStringLiteral(
            "[FWDNWindowsUART::SendData:166] Failed send data(0 / 4)")));
}

QTEST_GUILESS_MAIN(FwdnOutputParserTests)
#include "fwdn-output-parser-tests.moc"
