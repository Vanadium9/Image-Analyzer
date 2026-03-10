#include "imageviewer.h"
#include "bmptilereader.h"
#include <QApplication>
#include <QClipboard>
#include <QColorSpace>
#include <QDir>
#include <QFileDialog>
#include <QImageReader>
#include <QImageWriter>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QPainter>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QStandardPaths>
#include <QStatusBar>
#include <QMouseEvent>
#include <QWidget>
#include <QDebug>
#include <QToolBar>
#include <QIcon>
#include <QObject>
#include <QStyle>
#include <QCommonStyle>
#include <QFuture>
#include <QFutureWatcher>
#include <QThread>
#include <QtMath>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>

#if defined(QT_PRINTSUPPORT_LIB)
#  include <QtPrintSupport/qtprintsupportglobal.h>

#  if QT_CONFIG(printdialog)
#    include <QPrintDialog>
#  endif
#endif

ImageViewer::ImageViewer(QWidget *parent)
    : QMainWindow(parent), graphicView(new ImageGraphicsView(this)), scene(new ImageGraphicsScene(this)),
    pixmapItem(nullptr), scaleFactor(1.0),
    tileCache(100)
{
    graphicView->setScene(scene);
    setCentralWidget(graphicView);
    graphicView->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    createActions();
    resize(QGuiApplication::primaryScreen()->availableSize() * 3 / 5);

    //connect(graphicView->horizontalScrollBar(), &QScrollBar::sliderReleased, this, &ImageViewer::loadVisibleTiles);
    //connect(graphicView->verticalScrollBar(), &QScrollBar::sliderReleased, this, &ImageViewer::loadVisibleTiles);
    connect(this, &ImageViewer::displayTile, this, &ImageViewer::addTileToScene, Qt::QueuedConnection);
}

bool ImageViewer::loadFile(const QString &fileName)
{
    if(isImageLarge){
        clearTiles();
        tileReader.closeFile();
        isImageLarge = false;
    }
    subsampleX = 1;
    subsampleY = 1;
    scaleFactor = 1.0;
    scene->clear();
    updateActions();
    this->fileName = fileName;
    file.setFileName(fileName);
    file.open(QIODevice::ReadOnly);
    qint64 fileSize = file.size();
    const qint64 maxMemoryLoadSize = 300 * 1024 * 1024;
    file.close();
    if (fileSize < maxMemoryLoadSize){
        const QImage newImage = BmpReader::read(fileName);
        if (newImage.isNull()) {
            QMessageBox::information(this, QGuiApplication::applicationDisplayName(),
                                     tr("Could not to open %1: %2")
                                         .arg(QDir::toNativeSeparators(fileName)));
            return false;
        }
        setImage(newImage);

        setWindowFilePath(fileName);

        const QString message = tr("Opened \"%1\", %2x%3, Depth: %4")
                                    .arg(QDir::toNativeSeparators(fileName)).arg(image.width()).arg(image.height()).arg(image.depth());
        statusBar()->showMessage(message);

        return true;
    }
    isImageLarge = true;
    updateActions();
    tileReader.openFile(this->fileName);
    QSize imageSize = tileReader.getImageSize();
    if (imageSize.isEmpty()) {
        QMessageBox::information(this, QGuiApplication::applicationDisplayName(),
                                 tr("Could not open %1 or invalid BMP format")
                                     .arg(QDir::toNativeSeparators(fileName)));
        return false;
    }

    imageWidth = imageSize.width();
    imageHeight = imageSize.height();

    scene->setSceneRect(0, 0, imageWidth, imageHeight);
    scaleFactor = 1.0;

    clearTiles();

    connect(graphicView->horizontalScrollBar(), &QScrollBar::sliderReleased, this, &ImageViewer::loadVisibleTiles);
    connect(graphicView->verticalScrollBar(), &QScrollBar::sliderReleased, this, &ImageViewer::loadVisibleTiles);

    loadVisibleTiles();

    setWindowFilePath(fileName);

    const QString message = tr("Opened \"%1\", %2x%3")
                                .arg(QDir::toNativeSeparators(fileName)).arg(imageWidth).arg(imageHeight);
    statusBar()->showMessage(message);
    return true;
}
void ImageViewer::clearTiles() {
    for (auto it = tiles.begin(); it != tiles.end();) {
        TileInfo* tileInfo = *it;
        scene->removeItem(tileInfo->item);
        delete tileInfo;
        it = tiles.erase(it);
    }
    tiles.clear();
    tileCache.clear();
}

QPixmap* ImageViewer::getTileFromCache(const QString& cacheKey) {
    return tileCache.object(cacheKey);
}

void ImageViewer::addTileToCache(const QString& cacheKey, const QPixmap& pixmap) {
    QPixmap* cachedPixmap = new QPixmap(pixmap);
    tileCache.insert(cacheKey, cachedPixmap);
}

void ImageViewer::loadVisibleTiles() {
    QRectF visibleRect = graphicView->mapToScene(graphicView->viewport()->rect()).boundingRect();
    scene->update();

    int startTileX = qFloor(visibleRect.left() / tileWidth);
    int startTileY = qFloor(visibleRect.top() / tileHeight);
    int endTileX = qCeil(visibleRect.right() / tileWidth);
    int endTileY = qCeil(visibleRect.bottom() / tileHeight);

    QList<TileInfo*> tilesToRemove;
    for (TileInfo* tileInfo : tiles) {
        if (tileInfo->x < startTileX || tileInfo->x > endTileX ||
            tileInfo->y < startTileY || tileInfo->y > endTileY) {
            tilesToRemove.append(tileInfo);
        }
    }

    for (TileInfo* tileInfo : tilesToRemove) {
        auto it = std::find(tiles.begin(), tiles.end(), tileInfo);
        if (it != tiles.end()) {
            tileCache.remove(tileInfo->cacheKey);
            delete tileInfo;
            tiles.erase(it);
        }
    }

    for (int y = startTileY; y <= endTileY; ++y) {
        for (int x = startTileX; x <= endTileX; ++x) {
            loadTile(x, y);
        }
    }
}

void ImageViewer::loadTile(int tileXIndex, int tileYIndex) {
    QString cacheKey = QString("%1_%2_%3_%4")
                           .arg(tileXIndex)
                           .arg(tileYIndex)
                           .arg(subsampleX)
                           .arg(subsampleY);

    for (TileInfo* tileInfo : tiles) {
        if (tileInfo->x == tileXIndex && tileInfo->y == tileYIndex &&
            tileInfo->subsampleX == subsampleX && tileInfo->subsampleY == subsampleY) {
            return;
        }
    }

    QPixmap* cachedPixmap = getTileFromCache(cacheKey);
    if (cachedPixmap) {
        emit displayTile(tileXIndex, tileYIndex, *cachedPixmap, subsampleX, subsampleY, cacheKey);
        return;
    }

    int sourceTileX = tileXIndex * tileWidth * subsampleX;
    int sourceTileY = tileYIndex * tileHeight * subsampleY;
    int sourceRegionWidth  = tileWidth  * subsampleX;
    int sourceRegionHeight = tileHeight * subsampleY;
    int subsampleXCopy = this->subsampleX;
    int subsampleYCopy = this->subsampleY;

    QFuture<QPixmap> future = QtConcurrent::run(
        [this, sourceTileX, sourceTileY, sourceRegionWidth, sourceRegionHeight, subsampleXCopy, subsampleYCopy]() -> QPixmap {
            QMutexLocker locker(&this->tileReaderMutex);
            QImage tileImage = tileReader.readTile(sourceTileX, sourceTileY, sourceRegionWidth, sourceRegionHeight, subsampleX, subsampleY);
            return QPixmap::fromImage(tileImage);
        }
        );

    QFutureWatcher<QPixmap>* watcher = new QFutureWatcher<QPixmap>(this);
    connect(watcher, &QFutureWatcher<QPixmap>::finished, this, [this, tileXIndex, tileYIndex, cacheKey, subsampleXCopy, subsampleYCopy, watcher, future]() {
            QPixmap pixmap = future.result();
            this->addTileToCache(cacheKey, pixmap);
            emit displayTile(tileXIndex, tileYIndex, pixmap, subsampleX, subsampleY, cacheKey);
            watcher->deleteLater();
        }, Qt::QueuedConnection);

    watcher->setFuture(future);
}

void ImageViewer::addTileToScene(int tileXIndex, int tileYIndex, const QPixmap& pixmap, int subsampleX, int subsampleY, const QString& cacheKey) {
    for (TileInfo* tileInfo : tiles) {
        if (tileInfo->x == tileXIndex && tileInfo->y == tileYIndex &&
            tileInfo->subsampleX == subsampleX && tileInfo->subsampleY == subsampleY) {
            return;
        }
    }

    if (!pixmap.isNull()) {
        int xPos = tileXIndex * tileWidth;
        int yPos = tileYIndex * tileHeight;

        QGraphicsPixmapItem* item = new QGraphicsPixmapItem(pixmap);
        item->setPos(xPos, yPos);
        scene->addItem(item);

        tiles.append(new TileInfo(tileXIndex, tileYIndex, subsampleX, subsampleY, pixmap, item, cacheKey));
    }
}

void ImageViewer::setImage(const QImage &newImage)
{
    image = newImage;
    if (image.colorSpace().isValid()){
        image.convertToColorSpace(QColorSpace::SRgb);

    }

    if ((pixmapItem != nullptr) && (pixmapItem->scene() == scene)) {
        scene->removeItem(pixmapItem);
        delete pixmapItem;
    }

    pixmapItem = new ImagePixmapItem(QPixmap::fromImage(image));
    graphicView->setPixmapItem(pixmapItem);
    scene->setSceneRect(0, 0, pixmapItem->boundingRect().width(), pixmapItem->boundingRect().height());
    scaleFactor = 1.0;

    fitToWindowAct->setChecked(false);
    updateActions();
}

bool ImageViewer::saveFile(const QString &fileName)
{
    QImageWriter writer(fileName);

    if (!writer.write(image)) {
        QMessageBox::information(this, QGuiApplication::applicationDisplayName(),
                                 tr("Could not save %1: %2")
                                     .arg(QDir::toNativeSeparators(fileName)), writer.errorString());
        return false;
    }
    const QString message = tr("Saved \"%1\"").arg(QDir::toNativeSeparators(fileName));
    statusBar()->showMessage(message);
    return true;
}

void ImageViewer::open()
{
    QString filePath = QFileDialog::getOpenFileName(0, "Open Dialog", "", "*.bmp");
    if (filePath.isNull() || filePath.isEmpty()){
        return;
    }
    loadFile(filePath);
}

void ImageViewer::saveAs()
{
    QString savingPath = QFileDialog::getSaveFileName(0, "", "", "*.bmp");
    if (savingPath.isNull() || savingPath.isEmpty()){
        return;
    }
    saveFile(savingPath);
}

void ImageViewer::print()
{
    Q_ASSERT(pixmapItem != nullptr);
    if (!pixmapItem) {
        QMessageBox::warning(this, tr("Error"), tr("No image to print."));
        return;
    }
#if defined(QT_PRINTSUPPORT_LIB) && QT_CONFIG(printdialog)
    QPrintDialog dialog(&printer, this);
    if (dialog.exec()) {
        QPainter painter(&printer);
        QPixmap pixmap = pixmapItem->pixmap();
        QRect rect = painter.viewport();
        QSize size = pixmap.size();
        size.scale(rect.size(), Qt::KeepAspectRatio);
        painter.setViewport(rect.x(), rect.y(), size.width(), size.height());
        painter.setWindow(pixmap.rect());
        painter.drawPixmap(0, 0, pixmap);
    }
#endif
}

void ImageViewer::copy()
{
#ifndef QT_NO_CLIPBOARD
    QGuiApplication::clipboard()->setImage(image);
#endif // !QT_NO_CLIPBOARD
}

#ifndef QT_NO_CLIPBOARD
static QImage clipboardImage()
{
    if (const QMimeData *mimeData = QGuiApplication::clipboard()->mimeData()) {
        if (mimeData->hasImage()) {
            const QImage image = qvariant_cast<QImage>(mimeData->imageData());
            if (!image.isNull())
                return image;
        }
    }
    return QImage();
}
#endif // !QT_NO_CLIPBOARD

void ImageViewer::paste()
{
#ifndef QT_NO_CLIPBOARD
    const QImage newImage = clipboardImage();
    if (newImage.isNull()) {
        statusBar()->showMessage(tr("No image in clipboard"));
    } else {
        setImage(newImage);
        setWindowFilePath(QString());
        const QString message = tr("Obtained image from clipboard, %1x%2, Depth: %3")
                                    .arg(newImage.width()).arg(newImage.height()).arg(newImage.depth());
        statusBar()->showMessage(message);
    }
#endif // !QT_NO_CLIPBOARD
}

// void ImageViewer::setScale1to2(){
//     if(isImageLarge){
//         clearTiles();
//         this->subsampleX = 2;
//         this->subsampleY = 2;
//         scene->setSceneRect(0, 0, imageWidth / 2, imageHeight / 2);
//         loadVisibleTiles();
//         return;
//     }
//     scaleFactor = 2.0;
//     pixmapItem->setScale(scaleFactor);
// }

void ImageViewer::normalSize()
{
    if (!normalSizeAct->isEnabled()){
        double scaleY = (double)image.height() / (double)graphicView->size().height();
        double scaleX = (double)image.width() / (double)graphicView->size().width();
        QTransform transform;
        transform.scale(scaleX, scaleY);
        pixmapItem->setTransform(transform, true);
        pixmapItem->setPos(0, 0);
    }
    scaleFactor = 1.0;
    pixmapItem->setScale(scaleFactor);
}

void ImageViewer::zoomIn(){
   // if (isImageLarge){
        scaleImage(0.5);
     //   return;
    //}
    //scaleImage(2.0);
}

void ImageViewer::zoomOut(){
    //if (isImageLarge){
        scaleImage(2.0);
      //  return;
    //}
    //scaleImage(0.5);
}

void ImageViewer::fitToWindow()
{
    graphicView->removeSelectedItem();
    bool fitToWindow = fitToWindowAct->isChecked();
    normalSize();
    double scaleY = (double)graphicView->size().height() / (double)pixmapItem->pixmap().height();
    double scaleX = (double)graphicView->size().width() / (double)pixmapItem->pixmap().width();
    QTransform transform;
    transform.scale(scaleX, scaleY);
    pixmapItem->setTransform(transform);
    pixmapItem->setPos(0, 0);

    if (!fitToWindow)
        normalSize();
    updateActions();
}

void ImageViewer::scaleProportional(){
    graphicView->removeSelectedItem();
    int windowSizeY = graphicView->size().height();
    int imageSizeY = pixmapItem->pixmap().height();
    double factor = (double)windowSizeY / (double)imageSizeY;
    pixmapItem->setScale(factor);
}

void ImageViewer::about()
{
    QMessageBox::about(this, tr("About Image Viewer"),
                       tr("<p>The <b>Image Viewer</b> example shows how to combine QLabel "
                          "and QScrollArea to display an image. QLabel is typically used "
                          "for displaying a text, but it can also display an image. "
                          "QScrollArea provides a scrolling view around another widget. "
                          "If the child widget exceeds the size of the frame, QScrollArea "
                          "automatically provides scroll bars. </p><p>The example "
                          "demonstrates how QLabel's ability to scale its contents "
                          "(QLabel::scaledContents), and QScrollArea's ability to "
                          "automatically resize its contents "
                          "(QScrollArea::widgetResizable), can be used to implement "
                          "zooming and scaling features. </p><p>In addition the example "
                          "shows how to use QPainter to print an image.</p>"));
}

void ImageViewer::showImageStatistic(){
    imageAnalyzer = new ImageAnalyzer(graphicView->getImageFromSelection());
    imageAnalyzer->analyzeImage();
    QVector<double> means = imageAnalyzer->getBrightnessMathematicalExpectation();
    QVector<double> deviations = imageAnalyzer->getBrightnessStandartDeviation();
    QString str = QString("Selected zone: %1\nPixel count: %2\nRed:\n  mathematical expectation: %3\n  standard deviation: %4\nGreen:\n  mathematical expectation: %5\n  standard deviation: %6\nBlue:\n  mathematical expectation: %7\n  standard deviation: %8\n")
                      .arg(graphicView->getSelectedRectData())
                      .arg(imageAnalyzer->getPixelCount())
                      .arg(means[0])
                      .arg(deviations[0])
                      .arg(means[1])
                      .arg(deviations[1])
                      .arg(means[2])
                      .arg(deviations[2]);
    dialog = new ImageStatisticsDialog(this, str);
    dialog->exec();
    delete dialog;
}

void ImageViewer::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    loadVisibleTiles();
}

void ImageViewer::showImageStatisticChart(){
    imageAnalyzer = new ImageAnalyzer(graphicView->getImageFromSelection());
    imageAnalyzer->analyzeImage();
    QVector<QVector<int>> pixelIntensityCounts = imageAnalyzer->getPixelIntensityCounts();
    chartDialog = new ImageStatisticChartDialog(this, pixelIntensityCounts);
    chartDialog->exec();
    delete chartDialog;
}

void ImageViewer::createActions()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));

    QAction *openAct = fileMenu->addAction(tr("&Open..."), this, &ImageViewer::open);
    openAct->setShortcut(QKeySequence::Open);

    saveAsAct = fileMenu->addAction(tr("&Save As..."), this, &ImageViewer::saveAs);
    saveAsAct->setEnabled(false);

    printAct = fileMenu->addAction(tr("&Print..."), this, &ImageViewer::print);
    printAct->setShortcut(QKeySequence::Print);
    printAct->setEnabled(false);

    fileMenu->addSeparator();

    QAction *exitAct = fileMenu->addAction(tr("E&xit"), this, &QWidget::close);
    exitAct->setShortcut(tr("Ctrl+Q"));

    QMenu *editMenu = menuBar()->addMenu(tr("&Edit"));

    copyAct = editMenu->addAction(tr("&Copy"), this, &ImageViewer::copy);
    copyAct->setShortcut(QKeySequence::Copy);
    copyAct->setEnabled(false);

    QAction *pasteAct = editMenu->addAction(tr("&Paste"), this, &ImageViewer::paste);
    pasteAct->setShortcut(QKeySequence::Paste);

    QMenu *viewMenu = menuBar()->addMenu(tr("&View"));

    zoomInAct = viewMenu->addAction(tr("Zoom In"), this, &ImageViewer::zoomIn);
    zoomInAct->setEnabled(false);
    zoomInAct->setShortcut(tr("Ctrl++"));

    zoomOutAct = viewMenu->addAction(tr("Zoom Out"), this, &ImageViewer::zoomOut);
    zoomOutAct->setEnabled(false);
    zoomOutAct->setShortcut(tr("Ctrl+-"));

    viewMenu->addSeparator();

    normalSizeAct = viewMenu->addAction(tr("&Normal Size"), this, &ImageViewer::normalSize);
    normalSizeAct->setShortcut(tr("Ctrl+S"));
    normalSizeAct->setEnabled(false);

    fitToWindowAct = viewMenu->addAction(tr("&Fit to Window"), this, &ImageViewer::fitToWindow);
    fitToWindowAct->setEnabled(false);
    fitToWindowAct -> setCheckable(true);
    fitToWindowAct->setShortcut(tr("Ctrl+F"));

    scaleProportionalAct = viewMenu->addAction(tr("&Proportional scaling"), this , &ImageViewer::scaleProportional);
    scaleProportionalAct -> setShortcut(tr("Ctrl+K"));
    scaleProportionalAct -> setEnabled(false);

    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));

    helpMenu->addAction(tr("&About"), this, &ImageViewer::about);
    helpMenu->addAction(tr("About &Qt"), this, &QApplication::aboutQt);

    QMenu *operations = menuBar() -> addMenu(tr("&Operations"));
    showImageStatisticAct = operations ->
                               addAction(tr("Show image statistic"), this, &ImageViewer::showImageStatistic);
    showImageStatisticAct -> setEnabled(false);

    showImageStatisticChartAct = operations ->
                                 addAction(tr("Show a pixel brightness chart by channels"), this, &ImageViewer::showImageStatisticChart);
    showImageStatisticChartAct -> setEnabled(false);

    QToolBar *toolbar = addToolBar("toolbar");

    QAction *fileButton = new QAction("File", this);
    QCommonStyle styleFileButton;
    fileButton->setIcon(styleFileButton.standardIcon(QStyle::SP_DialogSaveButton));
    fileButton->setMenu(fileMenu);
    toolbar->addAction(fileButton);
    toolbar->addSeparator();
    QAction *viewButton = new QAction("View", this);
    QCommonStyle styleViewButton;
    viewButton->setIcon(styleViewButton.standardIcon(QStyle::SP_FileDialogContentsView));
    viewButton->setMenu(viewMenu);
    toolbar->addAction(viewButton);
}

void ImageViewer::updateActions()
{
    saveAsAct->setEnabled(!image.isNull());
    copyAct->setEnabled(!image.isNull());
    normalSizeAct->setEnabled(!fitToWindowAct->isChecked() and !isImageLarge);
    zoomInAct->setEnabled(!fitToWindowAct->isChecked() and !(isImageLarge and subsampleX == 1) and scaleFactor > 0.0078125);
    zoomOutAct->setEnabled(!fitToWindowAct->isChecked() and !(isImageLarge and subsampleX == 16384) and scaleFactor < 64);
    scaleProportionalAct -> setEnabled(!fitToWindowAct ->isChecked() & !isImageLarge);
    fitToWindowAct->setEnabled(!image.isNull() & !isImageLarge);
    showImageStatisticAct->setEnabled(!image.isNull() & !isImageLarge);
    showImageStatisticChartAct->setEnabled(!image.isNull() & !isImageLarge);
}

void ImageViewer::scaleImage(double factor)
{
    if(isImageLarge){
        clearTiles();
        this->subsampleX *= factor;
        this->subsampleY *= factor;
        //qDebug() << subsampleX << subsampleY;
        scene->setSceneRect(0, 0, imageWidth / subsampleX, imageHeight / subsampleY);
        loadVisibleTiles();
        updateActions();
        return;
    }
    graphicView->removeSelectedItem();
    scaleFactor *= factor;
    //qDebug() << scaleFactor;
    pixmapItem->setScale(scaleFactor);
    updateActions();
}

