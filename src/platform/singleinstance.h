#pragma once

#include <QLocalServer>
#include <QLockFile>
#include <QObject>
#include <QString>

class SingleInstance : public QObject
{
    Q_OBJECT

public:
    enum Result { Primary, Forwarded, Failed };

    explicit SingleInstance(const QString &directory);
    Result start(const QString &path);
    void ready();

signals:
    void openRequested(const QString &path);

private:
    bool eventFilter(QObject *object, QEvent *event) override;
    void acceptRequests();
    void request(const QString &path);

    QLockFile m_lock;
    QLocalServer m_server;
    QString m_name;
    QString m_pending;
    bool m_ready = false;
};
