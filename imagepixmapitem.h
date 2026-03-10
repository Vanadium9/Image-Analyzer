#ifndef IMAGEPIXMAPITEM_H
#define IMAGEPIXMAPITEM_H

#include <QGraphicsPixmapItem>
#include <QGraphicsSceneMouseEvent>
#include <QObject>
#include <QToolTip>
#include <QApplication>
#include <QDebug>

class ImagePixmapItem : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT

public:
     explicit ImagePixmapItem(const QPixmap &pixmap, QGraphicsItem *parent = nullptr);
protected:

    void hoverMoveEvent(QGraphicsSceneHoverEvent *event) override;
};

#endif // IMAGEPIXMAPITEM_H
