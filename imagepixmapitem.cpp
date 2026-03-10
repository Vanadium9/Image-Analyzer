#include "imagepixmapitem.h"

ImagePixmapItem::ImagePixmapItem(const QPixmap &pixmap, QGraphicsItem *parent) : QGraphicsPixmapItem(pixmap, parent) {
    setAcceptHoverEvents(true);
}

void ImagePixmapItem::hoverMoveEvent(QGraphicsSceneHoverEvent *event){
    QPoint cursorPos = event->pos().toPoint();
    QString message = tr("%1,%2").arg(cursorPos.x()).arg(cursorPos.y());
    QPoint screenPos = event->screenPos();
    screenPos.setY(screenPos.y() + 5);
    QToolTip::showText(screenPos, message, QApplication::widgetAt(screenPos));
    event->accept();
}
