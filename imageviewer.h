#ifndef IMAGEVIEWER_H
#define IMAGEVIEWER_H

#include <QMainWindow>
#include <QImage>
#include <QGraphicsView>
#include <QScreen>
#include <QCache>
#include <QSemaphore>
#include <QTimer>
#include "imagestatisticsdialog.h"
#include "imageanalyzer.h"
#include "imagestatisticchartdialog.h"
#include "imagepixmapitem.h"
#include "imagegraphicsscene.h"
#include "imagegraphicsview.h"
#include "tileinfo.h"
#include "bmptilereader.h"
#include "bmpreader.h"
#include <QMutex>
#include <QMutexLocker>

#if defined(QT_PRINTSUPPORT_LIB)
#  include <QtPrintSupport/qtprintsupportglobal.h>

#  if QT_CONFIG(printer)
#    include <QPrinter>
#  endif
#endif

QT_BEGIN_NAMESPACE
class QAction;
class QLabel;
class QMenu;
class QScrollArea;
class QScrollBar;
QT_END_NAMESPACE

class ImageViewer : public QMainWindow
{
    Q_OBJECT

public:
    ImageViewer(QWidget *parent = nullptr);
    bool loadFile(const QString &fileName);

private slots:
    void open();
    void saveAs();
    void print();
    void copy();
    void paste();
    void zoomIn();
    void zoomOut();
    void normalSize();
    void fitToWindow();
    void scaleProportional();
    void about();
    void showImageStatistic();
    void showImageStatisticChart();
    void loadVisibleTiles();
    void loadTile(int tileX, int tileY);
    void clearTiles();
    void addTileToScene(int tileXIndex, int tileYIndex, const QPixmap& pixmap, int subsampleX, int subsampleY, const QString& cacheKey);

signals:
    void tileLoaded(int tileXIndex, int tileYIndex, const QPixmap& pixmap, int subsampleX, int subsampleY, const QString& cacheKey);
    void displayTile(int tileXIndex, int tileYIndex, const QPixmap& pixmap, int subsampleX, int subsampleY, const QString& cacheKey);

private:
    void createActions();
    void createMenus();
    void updateActions();
    bool saveFile(const QString &fileName);
    void setImage(const QImage &newImage);
    void scaleImage(double factor);
    void resizeEvent(QResizeEvent *event) override;
    QPixmap* getTileFromCache(const QString& cacheKey);
    void addTileToCache(const QString& cacheKey, const QPixmap& pixmap);

    int imageWidth;
    int imageHeight;
    int tileWidth = 64;
    int tileHeight = 64;
    int subsampleX = 1;
    int subsampleY = 1;
    QFile file;
    bool isImageLarge = false;
    bmpTileReader tileReader;
    QMutex tileReaderMutex;
    QCache<QString, QPixmap> tileCache;
    QList<TileInfo*> tiles;
    QString fileName;
    QImage image;
    ImageGraphicsView *graphicView;
    ImageGraphicsScene *scene;
    ImagePixmapItem *pixmapItem;
    double scaleFactor = 1;
    ImageAnalyzer *imageAnalyzer;
    ImageStatisticsDialog *dialog;
    ImageStatisticChartDialog *chartDialog;

#if defined(QT_PRINTSUPPORT_LIB) && QT_CONFIG(printer)
    QPrinter printer;
#endif

    QAction *saveAsAct;
    QAction *printAct;
    QAction *copyAct;
    QAction *normalSizeAct;
    QAction *fitToWindowAct;
    QAction *scaleProportionalAct;
    QAction *showImageStatisticAct;
    QAction *showImageStatisticChartAct;
    QAction *zoomInAct;
    QAction *zoomOutAct;
};

#endif
