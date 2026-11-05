// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <optional>

#include <QString>

class FwdnOutputParser
{
public:
    enum class Mode {
        Standard,
        Vcp
    };

    void begin(Mode mode, qint64 imageSize);
    void reset();
    std::optional<int> feed(QString text);
    std::optional<int> finish();
    static bool indicatesAiBootModeRequired(const QString &text);
    static bool indicatesAiConnectionRequired(const QString &text);
    static bool indicatesAiNetworkRequired(const QString &text);
    static bool indicatesAiUsbConnectionRequired(const QString &text);
    static bool indicatesD3ConnectionRequired(const QString &text);
    static bool indicatesD3BootModeRequired(const QString &text);
    static bool indicatesVcpConnectionRequired(const QString &text);
    static bool indicatesVcpFwdnFailure(const QString &text);
    static bool indicatesVcpUsbConnectionRequired(const QString &text);

private:
    std::optional<int> parseProgress(const QString &text);
    std::optional<int> acceptProgress(int progress);

    Mode m_mode = Mode::Standard;
    qint64 m_imageSize = 0;
    QString m_preambleBuffer;
    QString m_lineBuffer;
    QString m_parseBuffer;
    int m_lastProgress = -1;
    bool m_writeStarted = false;
    bool m_active = false;
};
