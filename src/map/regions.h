#pragma once

#include <QByteArray>
#include <QPointF>
#include <QString>

// The province and country, or at sea the sea. Both on the water near a coast, where a harbor may be;
// empty where neither is known.
struct Region {
    QString land, sea;
};

// Longitude and latitude. Reads the table packed in the app, so it works without internet.
Region regionAt(QPointF place);
// The same from a table as scripts/regions.py writes it.
Region regionIn(const QByteArray &table, QPointF place);
