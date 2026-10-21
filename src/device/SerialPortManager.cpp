#include "SerialPortManager.h"

#include "IDeviceBackend.h"

#include <QCollator>
#include <QSet>
#include <QVariantMap>

#include <algorithm>

SerialPortManager::SerialPortManager(QObject *parent)
    : QObject(parent)
    , m_backend(createDeviceBackend())
{
    m_refreshTimer.setInterval(1000);
    connect(&m_refreshTimer, &QTimer::timeout,
            this, &SerialPortManager::refresh);
    refresh();
    m_refreshTimer.start();
}

SerialPortManager::~SerialPortManager() = default;

QVariantList SerialPortManager::ports() const { return m_ports; }
int SerialPortManager::selectedPortPosition() const
{
    return m_selectedPortPosition;
}
QString SerialPortManager::selectedPortName() const
{
    return m_selectedPortName;
}
QString SerialPortManager::selectedPortNumber() const
{
    return m_selectedPortNumber;
}
QString SerialPortManager::errorString() const { return m_errorString; }

void SerialPortManager::refresh()
{
    QString scanError;
    QList<SerialPortInfo> scanned = m_backend->scanSerialPorts(&scanError);

    // Natural order keeps COM3 before COM10 and ttyUSB2 before ttyUSB10.
    QCollator collator;
    collator.setNumericMode(true);
    std::sort(scanned.begin(), scanned.end(),
              [&collator](const SerialPortInfo &left,
                          const SerialPortInfo &right) {
                  return collator.compare(left.name, right.name) < 0;
              });

    QVariantList nextPorts;
    QSet<QString> seenPorts;
    for (const SerialPortInfo &info : scanned) {
        const QString key = info.name.toUpper();
        if (seenPorts.contains(key))
            continue;
        seenPorts.insert(key);

        QVariantMap port;
        port.insert(QStringLiteral("name"), info.name);
        // "number" stays the QML-facing key; it holds the FWDN port token.
        port.insert(QStringLiteral("number"), info.token);
        port.insert(QStringLiteral("description"), info.description);
        port.insert(QStringLiteral("label"), info.description.isEmpty()
                        ? info.name
                        : QStringLiteral("%1 - %2").arg(info.name,
                                                         info.description));
        nextPorts.append(port);
    }

    int nextPosition = -1;
    for (int i = 0; i < nextPorts.size(); ++i) {
        if (nextPorts.at(i).toMap().value(QStringLiteral("name")).toString()
            == m_selectedPortName) {
            nextPosition = i;
            break;
        }
    }
    if (nextPosition < 0 && nextPorts.size() == 1)
        nextPosition = 0;

    const QString nextName = nextPosition >= 0
        ? nextPorts.at(nextPosition).toMap()
              .value(QStringLiteral("name")).toString()
        : QString();
    const QString nextNumber = nextPosition >= 0
        ? nextPorts.at(nextPosition).toMap()
              .value(QStringLiteral("number")).toString()
        : QString();
    const bool listChanged = nextPorts != m_ports;
    const bool selectionChanged = nextPosition != m_selectedPortPosition
        || nextName != m_selectedPortName
        || nextNumber != m_selectedPortNumber;

    m_ports = nextPorts;
    m_selectedPortPosition = nextPosition;
    m_selectedPortName = nextName;
    m_selectedPortNumber = nextNumber;
    if (listChanged)
        emit portsChanged();
    if (selectionChanged)
        emit selectedPortChanged();
    setErrorString(scanError);
}

void SerialPortManager::selectPortAt(int position)
{
    if (position < 0 || position >= m_ports.size())
        return;
    const QVariantMap port = m_ports.at(position).toMap();
    const QString name = port.value(QStringLiteral("name")).toString();
    const QString number = port.value(QStringLiteral("number")).toString();
    if (position == m_selectedPortPosition
        && name == m_selectedPortName
        && number == m_selectedPortNumber)
        return;

    m_selectedPortPosition = position;
    m_selectedPortName = name;
    m_selectedPortNumber = number;
    emit selectedPortChanged();
}

void SerialPortManager::setErrorString(const QString &message)
{
    if (m_errorString == message)
        return;
    m_errorString = message;
    emit errorStringChanged();
}
