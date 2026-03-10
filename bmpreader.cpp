#include "bmpreader.h"
#include <QDebug>

BmpReader::BmpReader() {}

QImage BmpReader::read(QString fileName){
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)){
        return QImage();
    }

    QByteArray data = file.readAll();
    file.close();

    if (data.size() < 14){
        return QImage();
    }

    uint32_t fileSize= *(uint32_t*)(data.data() + 2);
    uint32_t dataOffset = *(uint32_t*)(data.data() + 10);

    if (data.size() < dataOffset){
        return QImage();
    }

    uint32_t width = *(uint32_t*)(data.data() + 18);
    uint32_t height = *(uint32_t*)(data.data() + 22);
    uint16_t bitsPerPixel = *(uint16_t*)(data.data() + 28);

    int stride = (((width * bitsPerPixel + 31) & ~31) >> 3);

    if (bitsPerPixel != 24){
        return QImage();
    }

    QImage image(width, height, QImage::Format_RGB888);

    const char* pixelData = data.data() + dataOffset;
    for (int y = 0; y < height; y++){
        for (int x = 0; x < width; x++){
            int index = ((height - 1 - y) * stride) + (x * bitsPerPixel / 8);
            image.setPixel(x, y, qRgb(pixelData[index+2], pixelData[index+1], pixelData[index]));
        }
    }

    return image;
}
