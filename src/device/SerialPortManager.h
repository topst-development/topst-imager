#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>

#include <memory>

class IDeviceBackend;

class SerialPortManager final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList ports READ ports NOTIFY portsChanged)
    Q_PROPERTY(int selectedPortPosition READ selectedPortPosition
               NOTIFY selectedPortChanged)
    Q_PROPERTY(QString selectedPortName READ selectedPortName
               NOTIFY selectedPortChanged)
    Q_PROPERTY(QString selectedPortNumber READ selectedPortNumber
               NOTIFY selectedPortChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)

public:
    explicit SerialPortManager(QObject *parent = nullptr);
    ~SerialPortManager() override;

    QVariantList ports() const;
    int selectedPortPosition() const;
    QString selectedPortName() const;
    QString selectedPortNumber() const;
    QString errorString() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void selectPortAt(int position);

signals:
    void portsChanged();
    void selectedPortChanged();
    void errorStringChanged();

private:
    void setErrorString(const QString &message);

    std::unique_ptr<IDeviceBackend> m_backend;
    QVariantList m_ports;
    int m_selectedPortPosition = -1;
    QString m_selectedPortName;
    QString m_selectedPortNumber;
    QString m_errorString;
    QTimer m_refreshTimer;
};
