#ifndef BMPTILEREADER_H
#define BMPTILEREADER_H

#include <QFile>
#include <QImage>
#include <QSize>

struct BmpInfo {
    uint32_t dataOffset;
    int32_t width;
    int32_t height;
    uint16_t bitsPerPixel;
    uint32_t stride;
};

class bmpTileReader {
public:
    bmpTileReader();
    ~bmpTileReader() { closeFile(); }

    bool openFile(const QString& fileName);
    void closeFile();

    QImage readTile(int tileX, int tileY, int tileWidth, int tileHeight, int subsampleX, int subsampleY);
    QSize getImageSize() const;


private:
    bool readBmpInfo();

    QFile file;
    BmpInfo bmpInfo;
};

#endif // BMPTILEREADER_H
