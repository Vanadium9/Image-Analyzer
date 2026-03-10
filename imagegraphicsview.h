#ifndef IMAGEGRAPHICSVIEW_H
#define IMAGEGRAPHICSVIEW_H

#include <QImage>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QMouseEvent>
#include <QDebug>
#include <QToolTip>
#include <QApplication>
#include "imagegraphicsscene.h"
#include "imagepixmapitem.h"

class ImageGraphicsView : public QGraphicsView
{
    Q_OBJECT

public:
    ImageGraphicsView(QWidget *parent = nullptr);

    void setScene(ImageGraphicsScene *scene);

    void setPixmapItem(ImagePixmapItem *pixmapItem);

    void setMouseEventsEnabled(bool comand);

    void removeSelectedItem();

    //bool isSelectionExist();

    QString getSelectedRectData();

    QImage getImageFromSelection();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    ImageGraphicsScene *scene;
    ImagePixmapItem *pixmapItem;
    QGraphicsRectItem *selectionRectItem;
    QPointF startPos;
    bool mouseEventsEnabled = true;
};

#endif // IMAGEGRAPHICSVIEW_H
