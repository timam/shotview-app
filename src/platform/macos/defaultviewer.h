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
    Q_PROPERTY(bool offering READ offering NOTIFY changed)

public:
    using QObject::QObject;

    QStringList formats() const { return m_formats.keys(); }
    QString status() const { return m_status; }
    bool busy() const { return !m_requested.isEmpty(); }
    bool offering() const { return m_offering; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void makeDefault(const QString &format);
    // Offer the common formats once per user, and only if ShotView opens none of them by default.
    Q_INVOKABLE void offer();
    Q_INVOKABLE void answerOffer(bool accepted);

signals:
    void changed();

protected:
    using Formats = QMap<QString, QString>;
    virtual std::optional<Formats> availableFormats() const;
    virtual void request(const QString &identifier);
    void finished();

private:
    void requestNext();

    Formats m_formats;
    QStringList m_queue;
    QString m_requested;
    QString m_status;
    bool m_offering = false;
    bool m_offerChecked = false;
};
