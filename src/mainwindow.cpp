#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_model = new SgpDataModel(this);
    ui->tableView->setModel(m_model);

    m_timer = new QTimer(this);
    m_timer->setInterval(40);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::slotUpdateFrame);

    connect(ui->btnConnect,    &QPushButton::clicked, this, &MainWindow::slotConnect);
    connect(ui->btnDisconnect, &QPushButton::clicked, this, &MainWindow::slotDisconnect);
    connect(ui->btnSaveHeat,   &QPushButton::clicked, this, &MainWindow::slotSaveHeat);
    connect(ui->btnSaveRaw,    &QPushButton::clicked, this, &MainWindow::slotSaveRaw);
}

// 连接相机（只修正判断逻辑，不改动功能）
void MainWindow::slotConnect()
{
    if (m_model->isConnected()) {
        QMessageBox::information(this, "提示", "已连接相机！");
        return;
    }

    bool ok = m_model->connectCamera("192.168.1.111", 80, "admin", "admin123");
    if (ok) {
        m_timer->start();
        QMessageBox::information(this, "成功", "连接成功！");
    } else {
        QMessageBox::warning(this, "失败", "连接失败！");
    }
}

// 断开相机（最小修正）
void MainWindow::slotDisconnect()
{
    if (!m_model->isConnected()) {
        QMessageBox::information(this, "提示", "未连接相机！");
        return;
    }

    m_timer->stop();
    m_model->disconnectCamera();
    ui->label->clear();
    QMessageBox::information(this, "成功", "已断开相机！");
}

// 更新画面（最小修正，适配640×512）
void MainWindow::slotUpdateFrame()
{
    if (!m_model->isConnected())
        return;

    m_model->updateFrame();
    QImage img = m_model->heatMap();
    if (!img.isNull()) {
        ui->label->setPixmap(QPixmap::fromImage(img).scaled(ui->label->size(), Qt::KeepAspectRatio));
    }
}

// 保存热图（增加空判断）
void MainWindow::slotSaveHeat()
{
    if (!m_model->isConnected()) {
        QMessageBox::warning(this, "提示", "请先连接相机！");
        return;
    }

    QString path = QFileDialog::getSaveFileName(this, "保存热图", "", "PNG图片 (*.png)");
    if (!path.isEmpty()) {
        m_model->saveHeatMapToFile(path);
        QMessageBox::information(this, "成功", "热图已保存！");
    }
}

// 保存原始温度raw（增加空判断）
void MainWindow::slotSaveRaw()
{
    if (!m_model->isConnected()) {
        QMessageBox::warning(this, "提示", "请先连接相机！");
        return;
    }

    // 这里改成 .raw
    QString path = QFileDialog::getSaveFileName(this, "保存原始温度数据", "", "RAW原始数据 (*.raw)");
    if (!path.isEmpty()) {
        m_model->saveRawTempCsv(path);
        QMessageBox::information(this, "成功", "RAW原始数据已保存！");
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}