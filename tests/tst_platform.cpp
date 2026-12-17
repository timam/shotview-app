#include "platform/desktop.h"
#include "platform/singleinstance.h"
#include "platform/trash.h"

#include <QFileInfo>
#include <QFileOpenEvent>
#include <QScreen>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWindow>

#include <chrono>
#include <future>

class PlatformTest : public QObject
{
    Q_OBJECT

private slots:
    void startupKeepsLatestLocalRequest()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        SingleInstance instance(dir.path());
        QSignalSpy opens(&instance, &SingleInstance::openRequested);
        QCOMPARE(instance.start(dir.filePath("one.jpg")), SingleInstance::Primary);
        const auto latest = dir.filePath("two.jpg");
        QFileOpenEvent open(latest);
        QCoreApplication::sendEvent(qApp, &open);
        QFileOpenEvent remote(QUrl("https://example.invalid/private.jpg"));
        QCoreApplication::sendEvent(qApp, &remote);
        QVERIFY(opens.isEmpty());
        instance.ready();
        QCOMPARE(opens.size(), 1);
        QCOMPARE(opens.constFirst().constFirst().toString(), latest);
    }

    void forwardAndReopen()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = dir.filePath(QStringLiteral("summer \u2600 01.jpg"));
        {
            SingleInstance instance(dir.path());
            QCOMPARE(instance.start({}), SingleInstance::Primary);
            QSignalSpy opens(&instance, &SingleInstance::openRequested);
            auto forwarded = std::async(std::launch::async, [&] {
                SingleInstance secondary(dir.path());
                return secondary.start(path);
            });
            QTRY_VERIFY(forwarded.wait_for(std::chrono::seconds(0)) == std::future_status::ready);
            QCOMPARE(forwarded.get(), SingleInstance::Forwarded);
            instance.ready();
            QCOMPARE(opens.size(), 1);
            QCOMPARE(opens.constFirst().constFirst().toString(), path);
        }
        SingleInstance next(dir.path());
        QCOMPARE(next.start(path), SingleInstance::Primary);
    }

    void toggleWindow()
    {
        QWindow window;
        Desktop desktop(window);
        desktop.show(true);
        QVERIFY(window.isVisible());
        QVERIFY(!window.flags().testFlag(Qt::FramelessWindowHint));
        const auto normal = window.geometry();
        desktop.toggle();
        QVERIFY(window.flags().testFlag(Qt::FramelessWindowHint));
        QCOMPARE(window.geometry(), window.screen()->geometry());
        desktop.toggle();
        QCOMPARE(window.geometry(), normal);
        QVERIFY(!window.flags().testFlag(Qt::FramelessWindowHint));
        window.close();
        QVERIFY(!window.isVisible());
    }

    void rejectNonFiles()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QString error;
        QVERIFY(!moveToTrash(dir.path(), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(QFileInfo::exists(dir.path()));
        QVERIFY(!moveToTrash(dir.filePath("missing.jpg"), &error));
    }
};

QTEST_MAIN(PlatformTest)
#include "tst_platform.moc"
