#ifndef BMPREADER_H
#define BMPREADER_H

#include <QFile>
#include <QByteArray>
#include <QImage>

class BmpReader
{
private:
    BmpReader();
public:
    static QImage read(QString fileName);
};

#endif // BMPREADER_H
