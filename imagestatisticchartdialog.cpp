#include "imagestatisticchartdialog.h"

ImageStatisticChartDialog::ImageStatisticChartDialog(QWidget *parent, QVector<QVector<int>> pixelIntensityCounts) : QDialog(parent) {
    ImageStatisticChartDialog::pixelIntensityCounts = pixelIntensityCounts;
    ImageStatisticChartDialog::layout = new QVBoxLayout;
    QToolBar *toolBar = new QToolBar(this);
    QPushButton *redButton = new QPushButton("R", this);
    redButton->setStyleSheet("color: red");
    QPushButton *greenButton = new QPushButton("G", this);
    greenButton->setStyleSheet("color: green");
    QPushButton *blueButton = new QPushButton("B", this);
    blueButton->setStyleSheet("color: blue");
    toolBar->addWidget(redButton);
    toolBar->addWidget(greenButton);
    toolBar->addWidget(blueButton);
    layout->setMenuBar(toolBar);
    chartView = new QChartView(this);
    chartView->setMinimumSize(800, 600);
    layout->addWidget(chartView);
    setLayout(layout);
    connect(redButton, &QPushButton::clicked, this, [this]() {drawChart(0); });
    connect(greenButton, &QPushButton::clicked, this, [this]() {drawChart(1); });
    connect(blueButton, &QPushButton::clicked, this, [this]() {drawChart(2); });
    setMinimumSize(800, 650);
}

void ImageStatisticChartDialog::drawChart(int index){

    QVector<int> channelIntensityCounts = ImageStatisticChartDialog::pixelIntensityCounts[index];

    QBarSet *set = new QBarSet(barSetNames[index]);
    set->setColor(Qt::GlobalColor(index+7));

    for (int i = 0; i < channelIntensityCounts.size(); ++i) {
        *set << channelIntensityCounts[i];
    }

    QBarSeries *series = new QBarSeries();
    series->append(set);

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(chartTitleNames[index]);
    chart->setAnimationOptions(QChart::SeriesAnimations);

    QValueAxis *axisX = new QValueAxis();
    axisX -> setRange(0, 255);
    axisX->setTickCount(18);
    axisX->setLabelFormat("%d");
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setTickCount(10);
    axisY->setLabelFormat("%d");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    chartView->setChart(chart);
    chartView->setRenderHint(QPainter::Antialiasing);

    layout->addWidget(chartView);
}
