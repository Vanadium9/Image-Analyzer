#ifndef IMAGEGRAPHICSSCENE_H
#define IMAGEGRAPHICSSCENE_H

#include <QGraphicsScene>
#include <QDebug>

class ImageGraphicsScene : public QGraphicsScene
{
    Q_OBJECT

public:
    explicit ImageGraphicsScene(QObject *parent = nullptr);

protected:
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
};

#endif // IMAGEGRAPHICSSCENE_H
