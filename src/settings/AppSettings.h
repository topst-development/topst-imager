#pragma once

#include <QObject>
#include <QSettings>

class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString language READ language WRITE setLanguage
               NOTIFY languageChanged)
    Q_PROPERTY(bool darkMode READ darkMode WRITE setDarkMode
               NOTIFY darkModeChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    QString language() const;
    bool darkMode() const;

public slots:
    void setLanguage(const QString &language);
    void setDarkMode(bool darkMode);

signals:
    void languageChanged();
    void darkModeChanged();

private:
    static QString validatedLanguage(const QString &language);

    QSettings m_settings;
    QString m_language;
    bool m_darkMode = false;
};
