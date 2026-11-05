// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class AiNetworkManager final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList adapters READ adapters NOTIFY adaptersChanged)
    Q_PROPERTY(int selectedAdapterPosition READ selectedAdapterPosition
               NOTIFY selectedAdapterChanged)
    Q_PROPERTY(QVariantMap selectedAdapter READ selectedAdapter
               NOTIFY selectedAdapterChanged)
    Q_PROPERTY(bool networkConfigured READ networkConfigured
               NOTIFY stateChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY stateChanged)

public:
    explicit AiNetworkManager(QObject *parent = nullptr);

    QVariantList adapters() const;
    int selectedAdapterPosition() const;
    QVariantMap selectedAdapter() const;
    bool networkConfigured() const;
    bool ready() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void selectAdapterAt(int position);

signals:
    void adaptersChanged();
    void selectedAdapterChanged();
    void stateChanged();

private:
    bool selectedAdapterHasRequiredAddress() const;

    QVariantList m_adapters;
    int m_selectedInterfaceIndex = 0;
    int m_selectedAdapterPosition = -1;
    bool m_networkConfigured = false;
    QTimer m_refreshTimer;
};
