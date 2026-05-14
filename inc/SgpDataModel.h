#ifndef SGPDATAMODEL_H
#define SGPDATAMODEL_H

#include <QAbstractTableModel>
#include <QImage>
#include <QVector>
#include "SgpParam.h"   // 必须加！解决8002801D核心
#include "SgpApi.h"

class SgpDataModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    explicit SgpDataModel(QObject *parent = nullptr);

    bool connectCamera(const QString& ip, int port, const QString& user, const QString& pwd);
    void disconnectCamera();
    bool isConnected() const;

    bool updateFrame();
    QImage heatMap() const;

    bool saveHeatMapToFile(const QString& path);
    bool saveRawTempCsv(const QString& path);

    int rowCount(const QModelIndex& parent) const override;
    int columnCount(const QModelIndex& parent) const override;
    QVariant data(const QModelIndex& index, int role) const override;

private:
    SGP_HANDLE   m_handle = 0;       // 官方句柄类型
    bool         m_connected = false;
    int          m_w = 0;
    int          m_h = 0;
    QImage       m_heatImg;
    QVector<float> m_tempData;
    QImage createHeatMapFromTemp(const QVector<float>& temps, int w, int h);
};
#endif