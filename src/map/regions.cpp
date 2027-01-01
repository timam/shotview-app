#include "map/regions.h"

#include <QFile>
#include <QtEndian>

Region regionIn(const QByteArray &table, QPointF place)
{
    // The magic, the counts of land and sea names and the length of the names, then the names one per
    // line, those of coasts last as land, tab and sea, then each row from south to north: its count of
    // runs, and each run's cells and name.
    constexpr int header = 12, rows = 9000, columns = 18000;
    const double x = place.x(), y = place.y();
    // Written so that NaN fails too.
    if (!(x >= -180 && x <= 180 && y >= -90 && y <= 90)
        || table.size() < header || !table.startsWith("RGN1"))
        return {};
    const auto u16 = [&](qsizetype at) { return qFromLittleEndian<quint16>(table.constData() + at); };
    const int lands = u16(4), seas = u16(6);
    const qsizetype length = qFromLittleEndian<quint32>(table.constData() + 8);
    if (length > table.size() - header)
        return {};
    const int column = qMin(int((x + 180) * 50), columns - 1);
    const int row = qMin(int((y + 90) * 50), rows - 1);
    qsizetype at = header + length;
    int found = 0;
    for (int i = 0; i < rows; ++i) {
        if (table.size() - at < 2)
            return {};
        const int runs = u16(at);
        at += 2;
        if ((table.size() - at) / 4 < runs)
            return {};
        if (i == row) {
            int end = 0;
            // Runs past the row's end are wrong already, and many more would overflow.
            for (int run = 0; run < runs && end <= columns; ++run) {
                const int start = end;
                end += u16(at + 4 * run);
                if (column >= start && column < end)
                    found = u16(at + 4 * run + 2);
            }
            if (end != columns)
                return {};
        }
        at += 4 * runs;
    }
    const auto names = table.mid(header, length).split('\n');
    if (at != table.size() || names.size() < lands + seas || found < 1 || found > names.size())
        return {};
    const auto name = QString::fromUtf8(names[found - 1]);
    if (found > lands + seas)
        return {name.section(u'\t', 0, 0), name.section(u'\t', 1)};
    return found <= lands ? Region{name, {}} : Region{{}, name};
}

Region regionAt(QPointF place)
{
    static const QByteArray table = [] {
        QFile file(":/map/regions.bin");
        return file.open(QFile::ReadOnly) ? file.readAll() : QByteArray();
    }();
    return regionIn(table, place);
}
