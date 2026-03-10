#include "imagestatisticsdialog.h"

ImageStatisticsDialog::ImageStatisticsDialog(QWidget *parent, QString str) : QDialog(parent) {
    QLabel *label = new QLabel;
    label -> setText(str);
    QVBoxLayout *layout = new QVBoxLayout;
    layout -> addWidget(label);
    setLayout(layout);
    setWindowTitle("Image statistics");
    setMinimumSize(200, 200);
}
