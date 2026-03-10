#include "tileinfo.h"
#include "qgraphicsscene.h"

TileInfo::TileInfo(int x, int y, int subsampleX, int subsampleY, const QPixmap& pixmap, QGraphicsPixmapItem* item, const QString& key)
    : x(x), y(y), subsampleX(subsampleX), subsampleY(subsampleY), pixmap(pixmap), item(item), cacheKey(key) {}
TileInfo::~TileInfo() {
    if (item && item->scene()) {
        item->scene()->removeItem(item);
    }
    delete item;
}
