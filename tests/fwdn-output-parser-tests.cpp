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

QTEST_GUILESS_MAIN(FwdnOutputParserTests)
#include "fwdn-output-parser-tests.moc"
