#include "imagegraphicsscene.h"

ImageGraphicsScene::ImageGraphicsScene(QObject *parent)
    : QGraphicsScene{parent}
{}

void ImageGraphicsScene::mouseMoveEvent(QGraphicsSceneMouseEvent *event){
    QGraphicsScene::mouseMoveEvent(event);
}


