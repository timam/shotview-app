#include "singleinstance.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDeadlineTimer>
#include <QDir>
#include <QFileOpenEvent>
#include <QLocalSocket>
#include <QThread>
#include <QTimer>
#include <QUrl>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {
constexpr int timeoutMs = 5000;
constexpr int maxRequestBytes = 512 * 1024;
}

SingleInstance::SingleInstance(const QString &directory)
    : m_lock(QDir(directory).filePath("viewer.lock"))
{
    // Windows permits multiple servers on the same pipe. Elect the owner before listening.
    m_lock.setStaleLockTime(0);
    const auto id = QCryptographicHash::hash(directory.toUtf8(), QCryptographicHash::Sha256);
    // Socket paths stop at 104 bytes on macOS, and a sandboxed app's temporary folder uses most of it.
    m_name = "ShotView-" + QString::fromLatin1(id.toHex().left(8));
}

SingleInstance::Result SingleInstance::start(const QString &path)
{
    const QByteArray message = path.toUtf8().toPercentEncoding() + '\n';
    if (message.size() > maxRequestBytes)
        return Failed;

    QDeadlineTimer deadline(timeoutMs);
    do {
        if (m_lock.tryLock()) {
            QLocalServer::removeServer(m_name);
            m_server.setSocketOptions(QLocalServer::UserAccessOption);
            connect(&m_server, &QLocalServer::newConnection, this, &SingleInstance::acceptRequests);
            if (!m_server.listen(m_name))
                return Failed;
            QCoreApplication::instance()->installEventFilter(this);
            m_pending = path;
            return Primary;
        }
        if (m_lock.error() != QLockFile::LockFailedError)
            return Failed;

        QLocalSocket socket;
        socket.connectToServer(m_name);
        if (socket.waitForConnected(100)) {
#ifdef Q_OS_WIN
            qint64 pid = 0;
            ULONG serverPid = 0;
            const auto pipe = reinterpret_cast<HANDLE>(socket.socketDescriptor());
            if (!m_lock.getLockInfo(&pid, nullptr, nullptr)
                || !GetNamedPipeServerProcessId(pipe, &serverPid) || pid != serverPid)
                return Failed;
            AllowSetForegroundWindow(serverPid);
#endif
            if (socket.write(message) != message.size())
                return Failed;
            while (socket.bytesToWrite() > 0) {
                if (deadline.hasExpired() || !socket.waitForBytesWritten(deadline.remainingTime()))
                    return Failed;
            }
            if ((socket.bytesAvailable() || socket.waitForReadyRead(timeoutMs))
                && socket.read(1) == "1")
                return Forwarded;
            return Failed;
        }
        // The owner may still be starting, or just closing its socket.
        QThread::msleep(20);
    } while (!deadline.hasExpired());
    return Failed;
}

void SingleInstance::acceptRequests()
{
    while (auto *socket = m_server.nextPendingConnection()) {
        socket->setReadBufferSize(maxRequestBytes);
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        QTimer::singleShot(timeoutMs, socket, &QLocalSocket::abort);
        const auto receive = [this, socket] {
            if (!socket->canReadLine())
                return;
            const auto line = socket->readLine(maxRequestBytes + 1);
            const auto path = QUrl::fromPercentEncoding(line.chopped(1));
            if ((!path.isEmpty() && !QDir::isAbsolutePath(path)) || path.contains(QChar::Null)) {
                socket->abort();
                return;
            }
            socket->write("1");
            socket->disconnectFromServer();
            request(path);
        };
        connect(socket, &QLocalSocket::readyRead, this, receive);
        receive();
    }
}

bool SingleInstance::eventFilter(QObject *object, QEvent *event)
{
    if (object != QCoreApplication::instance() || event->type() != QEvent::FileOpen)
        return false;
    const auto url = static_cast<QFileOpenEvent *>(event)->url();
    if (url.isLocalFile())
        request(url.toLocalFile());
    return true;
}

void SingleInstance::request(const QString &path)
{
    if (m_ready)
        emit openRequested(path);
    else if (!path.isEmpty())
        m_pending = path;
}

void SingleInstance::ready()
{
    m_ready = true;
    if (!m_pending.isEmpty())
        emit openRequested(m_pending);
    m_pending.clear();
}
