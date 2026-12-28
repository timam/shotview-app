#pragma once

#include <QHash>
#include <QObject>
#include <QQuickImageProvider>
#include <QVariant>

class QWindow;

// The other apps that can open the current photo, and the one the user usually picks.
class OpenIn : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString photo READ photo WRITE setPhoto NOTIFY changed)
    Q_PROPERTY(QVariantList apps READ apps NOTIFY changed)
    Q_PROPERTY(QVariantMap usual READ usual NOTIFY changed)

public:
    struct App
    {
        QString id;
        QString name;
        // A photo app, or one the user has chosen before.
        bool likely = false;
        bool operator==(const App &) const = default;
    };

    explicit OpenIn(QObject *parent = nullptr);

    QString photo() const { return m_photo; }
    void setPhoto(const QString &photo);
    // Each has an id, a name and likely. The likely ones come first.
    QVariantList apps() const;
    // Empty until the user picks one, or when it can't open this photo.
    QVariantMap usual() const;

    // Notices apps installed or deleted since the last look.
    void refresh();
    // One app serves every photo. RAW gets its own when that app can't open it.
    Q_INVOKABLE void makeUsual(const QString &id);
    Q_INVOKABLE void open(const QString &id);
    // Opens the macOS window that picks any app.
    Q_INVOKABLE void chooseOther(QWindow *window);

signals:
    void changed();
    void chosen(const QString &id);
    void failed(const QString &name);

protected:
    virtual QList<App> installed(const QString &photo, const QStringList &added) const;
    virtual void launch(const QString &photo, const QString &id);
    void launched(const QString &name, bool opened);

private:
    QList<App> list() const;
    QString usualId() const;

    QString m_photo;
    // By file name extension, because macOS needs a moment for the first answer.
    mutable QHash<QString, QList<App>> m_apps;
};

// The symbol on an app's icon in white, without the icon's own background, filling the size.
QImage whiteIcon(const QImage &icon, int size);

// Gives the white icon for an app's bundle ID, or the icon in its own colors for color/<bundle ID>.
class AppIconProvider final : public QQuickImageProvider
{
public:
    AppIconProvider() : QQuickImageProvider(Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
