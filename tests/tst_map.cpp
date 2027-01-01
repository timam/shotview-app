#include "map/regions.h"

#include <QFile>
#include <QtEndian>
#include <QtTest>

class MapTest : public QObject
{
    Q_OBJECT

private slots:
    void regionAt_data()
    {
        QTest::addColumn<QPointF>("place");
        QTest::addColumn<QString>("land");
        QTest::addColumn<QString>("sea");
        QTest::newRow("Quiraing") << QPointF(-6.2905, 57.6282) << "Highland, Scotland" << "";
        QTest::newRow("San Francisco") << QPointF(-122.4075, 37.788) << "California, United States" << "";
        QTest::newRow("Dhaka") << QPointF(90.41, 23.81) << "Dhaka, Bangladesh" << "";
        QTest::newRow("harbor of Reine") << QPointF(13.0906, 67.9324) << "Nordland, Norway" << "";
        QTest::newRow("off the Golden Gate") << QPointF(-122.6, 37.75) << "" << "Pacific Ocean";
        // Natural Earth gives these only the country they belong to, not a unit of it.
        QTest::newRow("Amsterdam") << QPointF(4.9041, 52.3676) << "North Holland, Netherlands" << "";
        QTest::newRow("Seville") << QPointF(-5.9845, 37.3891) << "Seville, Spain" << "";
        QTest::newRow("name said once") << QPointF(7.42, 43.735) << "Monaco" << "";
    }

    void regionAt()
    {
        QFETCH(QPointF, place);
        const auto region = ::regionAt(place);
        QTEST(region.land, "land");
        QTEST(region.sea, "sea");
    }

    void edgesOfTheWorld()
    {
        for (const auto &place : {QPointF(179.99, 0), QPointF(180, 0), QPointF(-180, -90), QPointF(0, 89.9),
                                  QPointF(0, 90), QPointF(180, 90)})
            ::regionAt(place);
        for (const auto &place : {QPointF(181, 0), QPointF(0, -91), QPointF(qQNaN(), 0), QPointF(0, qInf()),
                                  QPointF(-1e300, 1e300)}) {
            const auto region = ::regionAt(place);
            QVERIFY(region.land.isEmpty() && region.sea.isEmpty());
        }
    }

    void cutOrWrongTableGivesNoNames()
    {
        QFile file(":/map/regions.bin");
        QVERIFY(file.open(QFile::ReadOnly));
        const auto table = file.readAll();
        const QPointF skye(-6.2905, 57.6282);
        QCOMPARE(regionIn(table, skye).land, "Highland, Scotland");
        const auto empty = [&](const QByteArray &bytes) {
            const auto region = regionIn(bytes, skye);
            return region.land.isEmpty() && region.sea.isEmpty();
        };
        for (const qsizetype size : {qsizetype(0), qsizetype(3), qsizetype(11), qsizetype(12), qsizetype(100),
                                     table.size() / 2, table.size() - 1})
            QVERIFY(empty(table.first(size)));
        QVERIFY(empty(table + '\0'));
        QVERIFY(empty(QByteArray(table.size(), '\xff')));
        // Magic, the counts of land and sea names, the length of the names.
        for (const int at : {0, 4, 6, 8}) {
            auto wrong = table;
            wrong[at] = '\xff';
            wrong[at + 1] = '\xff';
            QVERIFY(empty(wrong));
        }
        // Runs that don't fill their row, and names that aren't there.
        const auto rows = 12 + qFromLittleEndian<quint32>(table.constData() + 8);
        auto wrong = table;
        for (qsizetype at = rows; at + 2 <= wrong.size();) {
            const int runs = qFromLittleEndian<quint16>(wrong.constData() + at);
            qToLittleEndian(quint16(1), wrong.data() + at + 2);
            at += 2 + 4 * runs;
        }
        QVERIFY(empty(wrong));
    }

    void wrongRuns()
    {
        // One name, and the same runs in every row.
        const auto made = [](int runs, quint16 cells, quint16 name) {
            QByteArray row(2 + 4 * runs, Qt::Uninitialized);
            qToLittleEndian(quint16(runs), row.data());
            for (int run = 0; run < runs; ++run) {
                qToLittleEndian(cells, row.data() + 2 + 4 * run);
                qToLittleEndian(name, row.data() + 4 + 4 * run);
            }
            return QByteArray("RGN1\1\0\0\0\4\0\0\0Here", 16) + row.repeated(9000);
        };
        QCOMPARE(regionIn(made(1, 18000, 1), {}).land, "Here");
        // A name past the end of the list.
        QVERIFY(regionIn(made(1, 18000, 2), {}).land.isEmpty());
        QVERIFY(regionIn(made(1, 18000, 65535), {}).land.isEmpty());
        // More cells than an int counts. One such row is enough, and 9000 would take gigabytes.
        auto wrong = made(1, 18000, 1);
        QByteArray row(2 + 4 * 65535, '\xff');
        wrong.replace(16 + 4500 * 6, 6, row);
        QVERIFY(regionIn(wrong, {}).land.isEmpty());
    }
};

QTEST_GUILESS_MAIN(MapTest)
#include "tst_map.moc"
