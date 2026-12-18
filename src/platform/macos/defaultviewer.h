#pragma once

#include <QMap>
#include <QObject>
#include <QStringList>

#include <optional>

class DefaultViewer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList formats READ formats NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)

public:
    using QObject::QObject;

    QStringList formats() const { return m_formats.keys(); }
    QString status() const { return m_status; }
    bool busy() const { return !m_requested.isEmpty(); }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void makeDefault(const QString &format);

signals:
    void changed();

protected:
    using Formats = QMap<QString, QString>;
    virtual std::optional<Formats> availableFormats() const;
    virtual void request(const QString &identifier);
    void finished();

private:
    Formats m_formats;
    QString m_requested;
    QString m_status;
};
