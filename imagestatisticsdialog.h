#ifndef IMAGESTATISTICSDIALOG_H
#define IMAGESTATISTICSDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QVBoxLayout>
#include <QString>
#include <QGuiApplication>


class ImageStatisticsDialog : public QDialog
{

    Q_OBJECT

public:
    ImageStatisticsDialog(QWidget *parent = nullptr, QString str = "");
};

#endif // IMAGESTATISTICSDIALOG_H
