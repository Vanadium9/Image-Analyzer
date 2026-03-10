#ifndef TILEINFO_H
#define TILEINFO_H

#include <QGraphicsPixmapItem> // QGraphicsPixmapItem
#include <QPixmap>
#include <QString>

class TileInfo {
public:
    int x;
    int y;
    int subsampleX;
    int subsampleY;
    QPixmap pixmap;
    QGraphicsPixmapItem* item;
    QString cacheKey;

    TileInfo(int x, int y, int subsampleX, int subsampleY, const QPixmap& pixmap, QGraphicsPixmapItem* item, const QString& key);
    ~TileInfo();
};

#endif // TILEINFO_H
