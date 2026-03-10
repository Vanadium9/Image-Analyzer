#include "imagegraphicsview.h"
#include <QToolTip>

ImageGraphicsView::ImageGraphicsView(QWidget *parent)
    : QGraphicsView(parent), scene(nullptr), selectionRectItem(nullptr), pixmapItem(nullptr) {
}

void ImageGraphicsView::setScene(ImageGraphicsScene *scene) {
    this->scene = scene;
    QGraphicsView::setScene(scene);
}

void ImageGraphicsView::setPixmapItem(ImagePixmapItem *item) {
    if (selectionRectItem != nullptr) {
        scene->removeItem(selectionRectItem);
        delete selectionRectItem;
        selectionRectItem = nullptr;
    }
    setMouseEventsEnabled(true);
    this->pixmapItem = item;
    if (scene) {
        scene->addItem(pixmapItem);
    }
}

QImage ImageGraphicsView::getImageFromSelection() {
    if (selectionRectItem != nullptr) {
        QRectF rect = selectionRectItem->rect();
        QImage image(rect.size().toSize(), QImage::Format_RGB888);
        image.fill(Qt::transparent);

        QPainter painter(&image);
        scene->render(&painter, QRectF(), rect);
        return image;
    } else {
        QRectF sceneRect = scene->sceneRect();
        QImage image(sceneRect.size().toSize(), QImage::Format_RGB888);
        image.fill(Qt::transparent);

        QPainter painter(&image);
        scene->render(&painter, QRectF(), sceneRect);
        return image;
    }
}

QString ImageGraphicsView::getSelectedRectData(){
    if (selectionRectItem != nullptr){
        QRectF normalizedRect = selectionRectItem->rect().normalized();
        return QString("X: %1, Y: %2, Width: %3, Height: %4")
            .arg(normalizedRect.x())
            .arg(normalizedRect.y())
            .arg(normalizedRect.width())
            .arg(normalizedRect.height());
    }
    return "All image";
}

void ImageGraphicsView::setMouseEventsEnabled(bool command) {
    this->mouseEventsEnabled = command;
}

void ImageGraphicsView::mousePressEvent(QMouseEvent *event) {
    if (!mouseEventsEnabled) {
        event->ignore();
        return;
    }

    if (event->button() == Qt::LeftButton) {
        if (pixmapItem == nullptr || scene == nullptr) {
            return;
        }

        startPos = mapToScene(event->pos());
        QRectF pixmapRect = pixmapItem->boundingRect();
        QRectF scenePixmapRect = pixmapItem->mapRectToScene(pixmapRect);

        if (selectionRectItem) {
            return;
        }

        if (!scenePixmapRect.contains(startPos)) {
            return;
        }

        selectionRectItem = new QGraphicsRectItem(QRectF(startPos, QSize()));
        scene->addItem(selectionRectItem);
    }
    QGraphicsView::mousePressEvent(event);
}

void ImageGraphicsView::mouseMoveEvent(QMouseEvent *event) {
    if ((selectionRectItem != nullptr) && (mouseEventsEnabled)) {
        QPointF currentPos = mapToScene(event->pos());
        QRectF rect(startPos, currentPos);
        rect = rect.normalized();

        if (pixmapItem != nullptr) {
            QRectF pixmapRect = pixmapItem->boundingRect();
            QRectF scenePixmapRect = pixmapItem->mapRectToScene(pixmapRect);

            if (!scenePixmapRect.contains(rect)) {
                if (rect.left() < scenePixmapRect.left()) {
                    rect.setLeft(scenePixmapRect.left());
                }
                if (rect.right() > scenePixmapRect.right()) {
                    rect.setRight(scenePixmapRect.right());
                }
                if (rect.top() < scenePixmapRect.top()) {
                    rect.setTop(scenePixmapRect.top());
                }
                if (rect.bottom() > scenePixmapRect.bottom()) {
                    rect.setBottom(scenePixmapRect.bottom());
                }
            }
        }

        selectionRectItem->setRect(rect);

        QString tooltipText = QString("X: %1, Y: %2, Width: %3, Height: %4")
                                  .arg(rect.x())
                                  .arg(rect.y())
                                  .arg(rect.width())
                                  .arg(rect.height());
        QToolTip::showText(QCursor::pos(), tooltipText, this);
    }
    QGraphicsView::mouseMoveEvent(event);
}

void ImageGraphicsView::mouseReleaseEvent(QMouseEvent *event) {
    if (!mouseEventsEnabled) {
        event->ignore();
        return;
    }
    if (event->button() == Qt::LeftButton){
        if (pixmapItem)
            setMouseEventsEnabled(false);
        QToolTip::hideText();
    }
    QGraphicsView::mouseReleaseEvent(event);
}

void ImageGraphicsView::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        if (selectionRectItem != nullptr) {
            scene->removeItem(selectionRectItem);
            delete selectionRectItem;
            selectionRectItem = nullptr;
        }
        if (pixmapItem)
            setMouseEventsEnabled(true);
    } else {
        QGraphicsView::keyPressEvent(event);
    }
}

void ImageGraphicsView::paintEvent(QPaintEvent *event) {
    QGraphicsView::paintEvent(event);

    if (selectionRectItem != nullptr) {
        QPainter painter(viewport());
        painter.setRenderHint(QPainter::Antialiasing);

        QPen blackPen(Qt::black);
        painter.setPen(blackPen);
        painter.drawRect(selectionRectItem->rect());

        QPen whitePen(Qt::white);
        whitePen.setDashPattern({3, 5});
        whitePen.setWidth(2);
        QColor semiTransparentWhite = QColor(255, 255, 255);
        whitePen.setColor(semiTransparentWhite);

        painter.setPen(whitePen);
        painter.drawRect(selectionRectItem->rect());
    }
}

void ImageGraphicsView::removeSelectedItem(){
    if (selectionRectItem != nullptr){
        scene->removeItem(selectionRectItem);
        delete selectionRectItem;
        selectionRectItem = nullptr;
    }
    mouseEventsEnabled = true;
}
