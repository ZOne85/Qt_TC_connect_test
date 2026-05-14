#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include "SgpDataModel.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void slotConnect();
    void slotDisconnect();
    void slotSaveHeat();
    void slotSaveRaw();
    void slotUpdateFrame();

private:
    Ui::MainWindow *ui;
    SgpDataModel* m_model;
    QTimer* m_timer;
};

#endif // MAINWINDOW_H