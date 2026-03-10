#include "imageanalyzer.h"
#include <cmath>

void ImageAnalyzer::calculatePixelCount(){
    ImageAnalyzer::pixelCount = image.height() * image.width();
}

void ImageAnalyzer::calculateBrightnessMathematicalExpectation(){
    QVector<double> means(3, 0.0);
    for (int y = 0; y < image.height(); y++){
        for (int x = 0; x < image.width(); x++){
            QColor color = image.pixelColor(x, y);
            means[0] += color.red();
            means[1] += color.green();
            means[2] += color.blue();
        }
    }
    for (double& mean : means){
        mean /= ImageAnalyzer::pixelCount;
    }
    ImageAnalyzer::means = means;
}

void ImageAnalyzer::calculateBrightnessStandartDeviation(){
    QVector<double> deviations(3, 0.0);
    for (int y = 0; y < image.height(); y++){
        for (int x = 0; x < image.width(); x++){
            QColor color = image.pixelColor(x, y);
            deviations[0] += pow((color.red() - ImageAnalyzer::means[0]), 2);
            deviations[1] += pow((color.green() - ImageAnalyzer::means[1]), 2);
            deviations[2] += pow((color.blue() - ImageAnalyzer::means[2]), 2);
        }
    }

    for (double& deviation : deviations){
        deviation /= ImageAnalyzer::pixelCount;
        deviation = sqrt(deviation);
    }
    ImageAnalyzer::deviations = deviations;
}

void ImageAnalyzer::calculatePixelIntensityCounts(){
    QVector<int> redChannel(256, 0);
    QVector<int> greenChannel(256, 0);
    QVector<int> blueChannel(256, 0);
    int height = image.height();
    int width = image.width();

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            QColor color = image.pixelColor(x, y);
            redChannel[color.red()]++;
            greenChannel[color.green()]++;
            blueChannel[color.blue()]++;
        }
    }

    ImageAnalyzer::pixelIntensityCounts = { redChannel, greenChannel, blueChannel };
}

void ImageAnalyzer::analyzeImage(){
    calculatePixelCount();
    calculateBrightnessMathematicalExpectation();
    calculateBrightnessStandartDeviation();
    calculatePixelIntensityCounts();
}

int ImageAnalyzer::getPixelCount() const{
    return ImageAnalyzer::pixelCount;
}

QVector<double> ImageAnalyzer::getBrightnessMathematicalExpectation() const{
    return ImageAnalyzer::means;
}

QVector<double> ImageAnalyzer::getBrightnessStandartDeviation() const{
    return ImageAnalyzer::deviations;
}

QVector<QVector<int>> ImageAnalyzer::getPixelIntensityCounts() const{
    return ImageAnalyzer::pixelIntensityCounts;
}
