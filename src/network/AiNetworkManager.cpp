// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#include "AiNetworkManager.h"

#include <QHostAddress>
#include <QNetworkAddressEntry>
#include <QNetworkInterface>

#include <algorithm>

namespace {
constexpr auto RequiredAddress = "192.168.0.8";
constexpr int RequiredPrefixLength = 24;

QStringList ipv4Addresses(const QNetworkInterface &adapter)
{
    QStringList result;
    for (const QNetworkAddressEntry &entry : adapter.addressEntries()) {
        if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol)
            continue;
        const int prefix = entry.prefixLength();
        result.append(prefix >= 0
                          ? QStringLiteral("%1/%2")
                                .arg(entry.ip().toString())
                                .arg(prefix)
                          : entry.ip().toString());
    }
    return result;
}
} // namespace

AiNetworkManager::AiNetworkManager(QObject *parent)
    : QObject(parent)
{
    m_refreshTimer.setInterval(1000);
    connect(&m_refreshTimer, &QTimer::timeout,
            this, &AiNetworkManager::refresh);
    refresh();
    m_refreshTimer.start();
}

QVariantList AiNetworkManager::adapters() const { return m_adapters; }

int AiNetworkManager::selectedAdapterPosition() const
{
    return m_selectedAdapterPosition;
}

QVariantMap AiNetworkManager::selectedAdapter() const
{
    if (m_selectedAdapterPosition < 0
        || m_selectedAdapterPosition >= m_adapters.size())
        return {};
    return m_adapters.at(m_selectedAdapterPosition).toMap();
}

bool AiNetworkManager::networkConfigured() const
{
    return m_networkConfigured;
}

bool AiNetworkManager::ready() const
{
    return m_networkConfigured;
}

void AiNetworkManager::refresh()
{
    QList<QNetworkInterface> interfaces;
    for (const QNetworkInterface &adapter : QNetworkInterface::allInterfaces()) {
        if (adapter.type() != QNetworkInterface::Ethernet
            || adapter.flags().testFlag(QNetworkInterface::IsLoopBack))
            continue;
        interfaces.append(adapter);
    }
    std::sort(interfaces.begin(), interfaces.end(),
              [](const QNetworkInterface &left,
                 const QNetworkInterface &right) {
                  return left.humanReadableName().localeAwareCompare(
                             right.humanReadableName()) < 0;
              });

    QVariantList nextAdapters;
    int nextPosition = -1;
    for (const QNetworkInterface &adapter : interfaces) {
        const QStringList addresses = ipv4Addresses(adapter);
        QVariantMap item;
        item.insert(QStringLiteral("interface_index"), adapter.index());
        item.insert(QStringLiteral("name"), adapter.humanReadableName());
        item.insert(QStringLiteral("description"), adapter.name());
        item.insert(QStringLiteral("ipv4"),
                    addresses.join(QStringLiteral(", ")));
        item.insert(QStringLiteral("label"),
                    QStringLiteral("%1%2")
                        .arg(adapter.humanReadableName(),
                             addresses.isEmpty()
                                 ? QString()
                                 : QStringLiteral(" · %1").arg(
                                       addresses.join(QStringLiteral(", ")))));
        if (adapter.index() == m_selectedInterfaceIndex)
            nextPosition = nextAdapters.size();
        nextAdapters.append(item);
    }

    if (nextPosition < 0) {
        nextPosition = nextAdapters.isEmpty() ? -1 : 0;
        m_selectedInterfaceIndex = nextPosition >= 0
            ? nextAdapters.at(nextPosition).toMap()
                  .value(QStringLiteral("interface_index")).toInt()
            : 0;
    }

    const bool adapterListChanged = nextAdapters != m_adapters;
    const bool selectionChanged = nextPosition != m_selectedAdapterPosition;
    m_adapters = nextAdapters;
    m_selectedAdapterPosition = nextPosition;
    if (adapterListChanged)
        emit adaptersChanged();
    if (selectionChanged)
        emit selectedAdapterChanged();

    const bool configured = selectedAdapterHasRequiredAddress();
    if (configured != m_networkConfigured) {
        m_networkConfigured = configured;
        emit stateChanged();
    }
}

void AiNetworkManager::selectAdapterAt(int position)
{
    if (position < 0 || position >= m_adapters.size()
        || position == m_selectedAdapterPosition)
        return;

    m_selectedAdapterPosition = position;
    m_selectedInterfaceIndex = m_adapters.at(position).toMap()
        .value(QStringLiteral("interface_index")).toInt();
    emit selectedAdapterChanged();
    refresh();
}

bool AiNetworkManager::selectedAdapterHasRequiredAddress() const
{
    if (m_selectedInterfaceIndex <= 0)
        return false;
    const QHostAddress required(QString::fromLatin1(RequiredAddress));
    const QNetworkInterface adapter = QNetworkInterface::interfaceFromIndex(
        m_selectedInterfaceIndex);
    for (const QNetworkAddressEntry &entry : adapter.addressEntries()) {
        if (entry.ip() == required
            && entry.prefixLength() == RequiredPrefixLength)
            return true;
    }
    return false;
}
