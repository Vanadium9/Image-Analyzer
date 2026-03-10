#ifndef IMAGESTATISTICCHARTDIALOG_H
#define IMAGESTATISTICCHARTDIALOG_H

#include <QApplication>
#include <QDialog>
#include <QVector>
#include <QVBoxLayout>
#include <QGuiApplication>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarSeries>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QPainter>
#include <QToolBar>
#include <QPushButton>
#include <QMenuBar>
#include <QMenu>

using namespace QtCharts;

class ImageStatisticChartDialog: public QDialog
{
    Q_OBJECT

public:

    ImageStatisticChartDialog(QWidget *parent = nullptr, QVector<QVector<int>> pixelIntensityCounts = {});

private:

    QVBoxLayout *layout;

    QVector<QVector<int>> pixelIntensityCounts;

    QStringList barSetNames = {"Red Channel", "Green Channel", "Blue Channel"};

    QStringList chartTitleNames = {"Histogram of Red Channel Intensities", "Histogram of Green Channel Intensities", "Histogram of Blue Channel Intensities"};

    QChartView *chartView;

    void drawChart(int index);

    void createActions();

    QAction *drawRedChannelIntensitiesChartAct;
    QAction *drawGreenChannelIntensitiesChartAct;
    QAction *drawBlueChannelIntensitiesChartAct;
};

#endif // IMAGESTATISTICCHARTDIALOG_H
