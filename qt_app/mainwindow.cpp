#include "mainwindow.h"
#include <QVBoxLayout>
#include <QMessageBox>
#include <QDateTime>
#include <QSerialPortInfo>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    // 创建UI
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    customPlot = new QCustomPlot(this);
    layout->addWidget(customPlot);
    setCentralWidget(centralWidget);
    setWindowTitle("简易示波器 - 温度实时显示");
    resize(800, 600);
    
    // 初始化曲线
    customPlot->addGraph();
    customPlot->graph(0)->setPen(QPen(Qt::blue));
    customPlot->xAxis->setLabel("Time (s)");
    customPlot->yAxis->setLabel("Temperature (°C)");
    customPlot->xAxis->setRange(0, 10); // 显示最近10秒数据
    customPlot->yAxis->setRange(20, 40); // 温度范围可调
    
    // 初始化串口
    serial = new QSerialPort(this);
    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    if (!ports.isEmpty()) {
        // 自动选择第一个可用串口，也可以手动修改为实际端口如"COM3"
        serial->setPortName(ports.first().portName());
        serial->setBaudRate(QSerialPort::Baud115200);
        serial->setDataBits(QSerialPort::Data8);
        serial->setParity(QSerialPort::NoParity);
        serial->setStopBits(QSerialPort::OneStop);
        serial->setFlowControl(QSerialPort::NoFlowControl);
        if (serial->open(QIODevice::ReadWrite)) {
            connect(serial, &QSerialPort::readyRead, this, &MainWindow::readSerialData);
            statusBar()->showMessage(QString("已成功连接到串口：%1").arg(serial->portName()));
        } else {
            QMessageBox::critical(this, "错误", "无法打开串口！请检查端口是否被占用或权限是否足够。");
        }
    } else {
        QMessageBox::warning(this, "提示", "未检测到可用串口，请确保STM32开发板已正确连接到电脑。");
    }
    
    startTime = QDateTime::currentDateTime().toMSecsSinceEpoch() / 1000.0;
    dataTimer = new QTimer(this);
    connect(dataTimer, &QTimer::timeout, this, &MainWindow::updatePlot);
    dataTimer->start(50); // 每50ms刷新一次画面，动画更流畅
}

MainWindow::~MainWindow()
{
    if (serial->isOpen())
        serial->close();
}

void MainWindow::readSerialData()
{
    QByteArray data = serial->readAll();
    // 简单解析，假设每行是一个完整的温度值
    QString dataStr = QString::fromUtf8(data);
    QStringList lines = dataStr.split("\r\n", Qt::SkipEmptyParts);
    foreach (QString line, lines) {
        bool ok;
        float temp = line.toFloat(&ok);
        if (ok) {
            double currentTime = QDateTime::currentDateTime().toMSecsSinceEpoch() / 1000.0 - startTime;
            timeData.append(currentTime);
            tempData.append(temp);
            // 限制数据点数量，避免内存溢出
            if (timeData.size() > 1000) {
                timeData.removeFirst();
                tempData.removeFirst();
            }
        }
    }
}

void MainWindow::updatePlot()
{
    if (timeData.isEmpty()) return;
    // 更新曲线数据
    customPlot->graph(0)->setData(timeData, tempData);
    // 实现动态滚动效果
    double lastTime = timeData.last();
    customPlot->xAxis->setRange(lastTime - 10, lastTime);
    // 自动调整Y轴范围
    customPlot->graph(0)->rescaleValueAxis(true);
    customPlot->replot(); // 重绘
}
