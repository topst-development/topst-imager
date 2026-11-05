// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "FwdnOutputParser.h"

#include <QRegularExpression>

bool FwdnOutputParser::indicatesAiBootModeRequired(const QString &text)
{
    static const QRegularExpression expression(
        QStringLiteral(
            R"(Waiting\s+for\s+SYNC\s+Response\s*\(\s*2\s*\))"),
        QRegularExpression::CaseInsensitiveOption);
    return expression.match(text).hasMatch();
}

bool FwdnOutputParser::indicatesAiNetworkRequired(const QString &text)
{
    static const QRegularExpression expression(
        QStringLiteral(R"(TCP\s+Socket\s+Open\s+Fail)"),
        QRegularExpression::CaseInsensitiveOption);
    return expression.match(text).hasMatch();
}

bool FwdnOutputParser::indicatesAiConnectionRequired(const QString &text)
{
    static const QRegularExpression expression(
        QStringLiteral(
            R"((TCP\s+recv\s*\(\s*\)\s+error)|(\[TCP\]\s*Failed\s+recv\s+data))"),
        QRegularExpression::CaseInsensitiveOption);
    return expression.match(text).hasMatch();
}

bool FwdnOutputParser::indicatesAiUsbConnectionRequired(const QString &text)
{
    static const QRegularExpression expression(
        QStringLiteral(
            R"(Failed\s+(?:to\s+)?open\s+(?:USB\s+)?Port)"),
        QRegularExpression::CaseInsensitiveOption);
    return expression.match(text).hasMatch();
}

bool FwdnOutputParser::indicatesD3BootModeRequired(const QString &text)
{
    static const QRegularExpression expression(
        QStringLiteral(
            R"((Failed\s+to\s+open\s+USB\s+Port)|(Please\s+re-connect\s+or\s+reboot\s+the\s+device)|(FWDN\s+Firmware\s+must\s+be\s+loaded)|(Please\s+check\s+--fwdn\s+option)|(You\s+need\s+to\s+check\s+mandatory\s+files))"),
        QRegularExpression::CaseInsensitiveOption);
    return expression.match(text).hasMatch();
}

bool FwdnOutputParser::indicatesD3ConnectionRequired(const QString &text)
{
    static const QRegularExpression expression(
        QStringLiteral(
            R"((\[main\s*:\s*\d+\]\s*Failed\s+write\s+command)|(\[main\s*:\s*\d+\]\s*Failed\s+FWDN))"),
        QRegularExpression::CaseInsensitiveOption);
    return expression.match(text).hasMatch();
}

bool FwdnOutputParser::indicatesVcpConnectionRequired(const QString &text)
{
    static const QRegularExpression expression(
        QStringLiteral(
            R"(Please\s+reset\s+target\s+board\s+and\s+retry\s+fwdn)"),
        QRegularExpression::CaseInsensitiveOption);
    return expression.match(text).hasMatch();
}

bool FwdnOutputParser::indicatesVcpFwdnFailure(const QString &text)
{
    static const QRegularExpression expression(
        QStringLiteral(
            R"((Failed\s+to\s+write\s+in\s+eFlash)|(\[main\s*:\s*140\]\s*Failed\s+FWDN))"),
        QRegularExpression::CaseInsensitiveOption);
    return expression.match(text).hasMatch();
}

bool FwdnOutputParser::indicatesVcpUsbConnectionRequired(
    const QString &text)
{
    static const QRegularExpression errorCodeExpression(
        QStringLiteral(R"(GetLastError\s*:\s*22)"),
        QRegularExpression::CaseInsensitiveOption);
    return errorCodeExpression.match(text).hasMatch();
}

void FwdnOutputParser::begin(Mode mode, qint64 imageSize)
{
    reset();
    m_mode = mode;
    m_imageSize = imageSize;
    m_writeStarted = mode == Mode::Vcp;
    m_active = true;
}

void FwdnOutputParser::reset()
{
    m_imageSize = 0;
    m_preambleBuffer.clear();
    m_lineBuffer.clear();
    m_parseBuffer.clear();
    m_lastProgress = -1;
    m_writeStarted = false;
    m_active = false;
}

std::optional<int> FwdnOutputParser::feed(QString text)
{
    if (!m_active || text.isEmpty())
        return std::nullopt;

    if (m_mode == Mode::Standard) {
        if (!m_writeStarted) {
            static const QString marker = QStringLiteral("Start Write");
            m_preambleBuffer.append(text);
            if (m_preambleBuffer.size() > 8192)
                m_preambleBuffer = m_preambleBuffer.right(8192);
            const qsizetype markerIndex = m_preambleBuffer.indexOf(
                marker, 0, Qt::CaseInsensitive);
            if (markerIndex < 0)
                return std::nullopt;
            m_writeStarted = true;
            text = m_preambleBuffer.mid(markerIndex + marker.size());
            m_preambleBuffer.clear();
        }
        return parseProgress(text);
    }

    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace(QChar('\r'), QChar('\n'));
    m_lineBuffer.append(text);

    std::optional<int> latest;
    qsizetype separatorIndex = -1;
    while ((separatorIndex = m_lineBuffer.indexOf(QChar('\n'))) >= 0) {
        const QString line = m_lineBuffer.left(separatorIndex).trimmed();
        m_lineBuffer.remove(0, separatorIndex + 1);
        if (const auto progress = parseProgress(line + QChar('\n')))
            latest = progress;
    }
    if (m_lineBuffer.size() > 8192)
        m_lineBuffer = m_lineBuffer.right(8192);
    return latest;
}

std::optional<int> FwdnOutputParser::finish()
{
    if (m_mode != Mode::Vcp || m_lineBuffer.trimmed().isEmpty())
        return std::nullopt;
    const QString line = m_lineBuffer.trimmed();
    m_lineBuffer.clear();
    return parseProgress(line + QChar('\n'));
}

std::optional<int> FwdnOutputParser::parseProgress(const QString &text)
{
    if (text.isEmpty())
        return std::nullopt;

    m_parseBuffer.append(text);
    if (m_parseBuffer.size() > 2048)
        m_parseBuffer = m_parseBuffer.right(2048);

    if (m_mode == Mode::Vcp) {
        static const QRegularExpression progressExpression(
            QStringLiteral(
                R"((\d{1,3})(?:\.\d+)?\s*%\s*\[[^\]]*\]\s*(\d+)\s*/\s*(\d+))"));
        int commandPercent = -1;
        auto matches = progressExpression.globalMatch(m_parseBuffer);
        while (matches.hasNext()) {
            const auto match = matches.next();
            const int displayedPercent = match.captured(1).toInt();
            const qint64 currentBytes = match.captured(2).toLongLong();
            const qint64 totalBytes = match.captured(3).toLongLong();
            if (displayedPercent >= 0 && displayedPercent <= 100
                && currentBytes >= 0 && totalBytes == m_imageSize) {
                commandPercent = displayedPercent;
            }
        }

        if (commandPercent < 0) {
            static const QRegularExpression ratioExpression(
                QStringLiteral(R"((\d+)\s*/\s*(\d+))"));
            auto ratios = ratioExpression.globalMatch(m_parseBuffer);
            while (ratios.hasNext()) {
                const auto match = ratios.next();
                const qint64 currentBytes = match.captured(1).toLongLong();
                const qint64 totalBytes = match.captured(2).toLongLong();
                if (currentBytes >= 0 && totalBytes > 0
                    && totalBytes == m_imageSize) {
                    commandPercent = qBound(
                        0, qRound(100.0 * currentBytes / totalBytes), 100);
                }
            }
        }
        return acceptProgress(commandPercent);
    }

    static const QRegularExpression percentExpression(
        QStringLiteral(R"((?:^|[^\d])(\d{1,3})(?:\.\d+)?\s*(?:%|\[))"));
    int commandPercent = -1;
    auto matches = percentExpression.globalMatch(m_parseBuffer);
    while (matches.hasNext()) {
        const int value = matches.next().captured(1).toInt();
        if (value >= 0 && value <= 100)
            commandPercent = value;
    }

    if (commandPercent < 0) {
        static const QRegularExpression ratioExpression(
            QStringLiteral(R"((\d+)\s*/\s*(\d+))"));
        auto ratios = ratioExpression.globalMatch(m_parseBuffer);
        while (ratios.hasNext()) {
            const auto match = ratios.next();
            const qint64 currentBytes = match.captured(1).toLongLong();
            const qint64 totalBytes = match.captured(2).toLongLong();
            if (currentBytes >= 0 && totalBytes > 0) {
                commandPercent = qBound(
                    0, qRound(100.0 * currentBytes / totalBytes), 100);
            }
        }
    }
    return acceptProgress(commandPercent);
}

std::optional<int> FwdnOutputParser::acceptProgress(int progress)
{
    if (progress < 0 || progress < m_lastProgress)
        return std::nullopt;
    m_lastProgress = progress;
    return progress;
}
