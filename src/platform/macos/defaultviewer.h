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
    Q_PROPERTY(QString offer READ offer NOTIFY changed)
    Q_PROPERTY(QString offerFormat READ offerFormat NOTIFY changed)
    Q_PROPERTY(bool confirms READ confirms CONSTANT)

public:
    using QObject::QObject;

    QStringList formats() const { return m_formats.keys(); }
    QString status() const { return m_status; }
    bool busy() const { return !m_requested.isEmpty(); }
    // Empty, "ask", "waiting" for macOS, or "done".
    QString offer() const { return m_offer; }
    QString offerFormat() const { return m_offerFormat; }
    // Newer macOS versions ask the user to confirm each change.
    bool confirms() const;

    // Returns whether macOS could tell which formats are left.
    Q_INVOKABLE bool refresh();
    Q_INVOKABLE void makeDefault(const QString &format);
    // Offers the open photo's format, at most once per launch and never on the first one.
    // An ignored offer returns once, on another day. An answered one never does.
    Q_INVOKABLE void offerFor(const QString &photo);
    Q_INVOKABLE void answerOffer(bool accepted);
    // The question was ignored, or its confirmation has been seen.
    Q_INVOKABLE void closeOffer();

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
    QString m_offer;
    QString m_offerFormat;
    bool m_offered = false;
};
