#include "bmptilereader.h"
#include <QFile>
#include <QtEndian>
#include <QDebug>

bmpTileReader::bmpTileReader() {}

bool bmpTileReader::openFile(const QString& fileName) {
    file.setFileName(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Ошибка открытия файла:" << fileName;
        return false;
    }

    if (!readBmpInfo()) {
        qDebug() << "Ошибка чтения заголовка BMP или неподдерживаемый формат.";
        file.close();
        return false;
    }

    return true;
}

void bmpTileReader::closeFile() {
    if (file.isOpen()) {
        file.close();
    }
}

bool bmpTileReader::readBmpInfo() {
    if (!file.isOpen() || file.size() < 54) {
        qDebug() << "Error";
        return false;
    }

    file.seek(10);
    file.read(reinterpret_cast<char*>(&bmpInfo.dataOffset), sizeof(uint32_t));
    bmpInfo.dataOffset = qFromLittleEndian(bmpInfo.dataOffset);

    file.seek(18);
    file.read(reinterpret_cast<char*>(&bmpInfo.width), sizeof(int32_t));
    bmpInfo.width = qFromLittleEndian(bmpInfo.width);

    file.seek(22);
    file.read(reinterpret_cast<char*>(&bmpInfo.height), sizeof(int32_t));
    bmpInfo.height = abs(qFromLittleEndian(bmpInfo.height));

    file.seek(28);
    file.read(reinterpret_cast<char*>(&bmpInfo.bitsPerPixel), sizeof(uint16_t));
    bmpInfo.bitsPerPixel = qFromLittleEndian(bmpInfo.bitsPerPixel);

    if (bmpInfo.bitsPerPixel != 24) {
        qDebug() << "Error";
        return false;
    }

    bmpInfo.stride = ((bmpInfo.width * bmpInfo.bitsPerPixel + 31) / 32) * 4;

    return true;
}

QImage bmpTileReader::readTile(int tileX, int tileY, int tileWidth, int tileHeight, int subsampleX, int subsampleY) {
    if (!file.isOpen()) {
        //qWarning() << "File not oppened!";
        return QImage();
    }

    const QImage::Format targetFormat = QImage::Format_RGB888;

    int imageWidth = bmpInfo.width;
    int imageHeight = bmpInfo.height;

    int subsampledTileWidth = qMax(1, tileWidth / subsampleX);
    int subsampledTileHeight = qMax(1, tileHeight / subsampleY);

    QImage tileImage(subsampledTileWidth, subsampledTileHeight, targetFormat);
    if (tileImage.isNull()) {
        qWarning() << "Не удалось создать QImage";
        return tileImage;
    }

    uchar* tilePixels = tileImage.bits();
    int tileBytesPerLine = tileImage.bytesPerLine();
    const int bytesPerPixel = bmpInfo.bitsPerPixel / 8;

    for (int y = 0; y < subsampledTileHeight; ++y) {
        uchar* tileLine = tilePixels + y * tileBytesPerLine;
        for (int x = 0; x < subsampledTileWidth; ++x) {
            int imageX = tileX + x * subsampleX;
            int imageY = tileY + y * subsampleY;

            if (imageX >= 0 && imageX < imageWidth && imageY >= 0 && imageY < imageHeight) {
                qint64 index = bmpInfo.dataOffset + imageY * bmpInfo.stride + imageX * bytesPerPixel;

                file.seek(index);
                uchar pixelData[3];
                if (file.read(reinterpret_cast<char*>(pixelData), 3) != 3) {
                    qWarning() << "Ошибка чтения пикселя!";
                    return QImage();
                }

                tileLine[x * 3 + 0] = pixelData[2];  // Красный
                tileLine[x * 3 + 1] = pixelData[1];  // Зеленый
                tileLine[x * 3 + 2] = pixelData[0];  // Синий

            } else {
                tileLine[x * 3 + 0] = 0;
                tileLine[x * 3 + 1] = 0;
                tileLine[x * 3 + 2] = 0;
            }
        }
    }

    return tileImage;
}

QSize bmpTileReader::getImageSize() const {
    return QSize(bmpInfo.width, abs(bmpInfo.height));
}
