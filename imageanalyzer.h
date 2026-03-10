#ifndef IMAGEANALYZER_H
#define IMAGEANALYZER_H

#include <QImage>

class ImageAnalyzer
{

public:
    ImageAnalyzer(){};

    ImageAnalyzer(const QImage& img): image(img) {};

    void analyzeImage();

    int getPixelCount() const;

    QVector<double> getBrightnessMathematicalExpectation() const;

    QVector<double> getBrightnessStandartDeviation() const;

    QVector<QVector<int>> getPixelIntensityCounts() const;

private:

    QImage image;

    int pixelCount;

    QVector<double> means;

    QVector<double> deviations;

    QVector<QVector<int>> pixelIntensityCounts;

    void calculatePixelCount();

    void calculateBrightnessMathematicalExpectation();

    void calculateBrightnessStandartDeviation();

    void calculatePixelIntensityCounts();
};

#endif // IMAGEANALYZER_H
