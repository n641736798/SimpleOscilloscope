#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QTimer>
#include "qcustomplot.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
private slots:
    void readSerialData(); // 读取串口数据
    void updatePlot();     // 更新曲线
private:
    QSerialPort *serial;
    QCustomPlot *customPlot;
    QTimer *dataTimer;
    QVector<double> timeData;  // X轴时间数据
    QVector<double> tempData;  // Y轴温度数据
    double startTime;
};

#endif // MAINWINDOW_H
