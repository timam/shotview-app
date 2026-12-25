#pragma once

#include <QMap>
#include <QObject>
#include <QStringList>

#include <optional>

class DefaultViewer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList formats READ formats NOTIFY changed)
    Q_PROPERTY(QStringList defaults READ defaults NOTIFY changed)
    Q_PROPERTY(QStringList rawFormats READ rawFormats NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString offer READ offer NOTIFY changed)
    Q_PROPERTY(QString offerFormat READ offerFormat NOTIFY changed)

public:
    // Counts this launch as a visit.
    explicit DefaultViewer(QObject *parent = nullptr);

    // Formats another app opens, and those ShotView already opens. Both are empty until refresh(),
    // or when macOS could not tell.
    QStringList formats() const { return m_formats.keys(); }
    QStringList defaults() const { return m_defaults.keys(); }
    // The camera formats among both, in order.
    QStringList rawFormats() const;
    QString status() const { return m_status; }
    bool busy() const { return !m_requested.isEmpty(); }
    // Empty, "ask", "waiting" for macOS, or "done".
    QString offer() const { return m_offer; }
    QString offerFormat() const { return m_offerFormat; }

    // Returns whether macOS could tell which formats are left.
    Q_INVOKABLE bool refresh();
    Q_INVOKABLE void makeDefault(const QString &format);
    // Apple's Preview takes a format back, because macOS has no way to leave one without an app.
    Q_INVOKABLE void giveBack(const QString &format);
    // Offers the open photo's format, at most once per launch and never on the first one.
    // Without a yes, it returns once, on another day.
    Q_INVOKABLE void offerFor(const QString &photo);
    // The user may choose another format than the open photo's.
    Q_INVOKABLE void acceptOffer(const QString &format);
    // The user said not now or ignored the question, or its confirmation has been seen.
    Q_INVOKABLE void closeOffer();

signals:
    void changed();

protected:
    using Formats = QMap<QString, QString>;
    struct Available
    {
        Formats others;
        Formats own;
    };
    virtual std::optional<Available> availableFormats() const;
    virtual void request(const QString &identifier, bool toPreview);
    void finished();

private:
    void change(const QString &format, bool toPreview);

    Formats m_formats;
    Formats m_defaults;
    QString m_requested;
    bool m_givingBack = false;
    QString m_status;
    QString m_offer;
    QString m_offerFormat;
    // Also true on the first visit, which only looks around.
    bool m_offered = false;
};
