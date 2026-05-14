#include "SgpDataModel.h"
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <cstring>


// 从原始温度数据生成伪彩色热图（640×512）
QImage SgpDataModel::createHeatMapFromTemp(const QVector<float>& temps, int w, int h)
{
    QImage img(w, h, QImage::Format_RGB888);

    float minT = 1000, maxT = -1000;
    for (float f : temps) {
        if (f < minT) minT = f;
        if (f > maxT) maxT = f;
    }
    if (maxT == minT) maxT = minT + 1;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float t = temps[y * w + x];
            float p = (t - minT) / (maxT - minT);
            int r = qBound(0, int(p * 255), 255);
            int g = 255 - r;
            int b = 128;
            img.setPixel(x, y, qRgb(r, g, b));
        }
    }
    return img;
}


SgpDataModel::SgpDataModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}


/*
bool SgpDataModel::connectCamera(const QString& ip, int port, const QString& user, const QString& pwd)
{
    // 1. 初始化设备（返回句柄，不是返回0！这是你报错根源）
    m_handle = SGP_InitDevice();
    if (m_handle == 0) {
        qDebug() << "SGP_InitDevice 失败";
        return false;
    }

    // 2. 登录
    int ret = SGP_Login(m_handle,
                        ip.toUtf8().constData(),
                        user.toUtf8().constData(),
                        pwd.toUtf8().constData(),
                        port);

    if (ret != SGP_OK) {
        SGP_UnInitDevice(m_handle);
        m_handle = 0;
        qDebug() << "SGP_Login 失败 ret:" << ret;
        return false;
    }

    // 3. 打开红外
    ret = SGP_OpenIrVideo(m_handle, nullptr, nullptr);
    if (ret != SGP_OK) {
        SGP_Logout(m_handle);
        SGP_UnInitDevice(m_handle);
        m_handle = 0;
        qDebug() << "SGP_OpenIrVideo 失败";
        return false;
    }

    m_connected = true;
    m_w = 640;    // 你的热像仪分辨率
    m_h = 512;
    qDebug() << "相机连接成功 640*512";
    return true;
}

*/
// 连接相机（修复8002801D + 正确调用SGP接口）
bool SgpDataModel::connectCamera(const QString& ip, int port, const QString& user, const QString& pwd)
{
    // 【这一行是你报错的唯一原因！】
    // 【以前的写法完全错误！】
    m_handle = SGP_CreateInstance();
    if (m_handle == NULL) {
        qDebug() << "创建设备实例失败！！！";
        return false;
    }

    // 登录
    int ret = SGP_Login(m_handle, ip.toUtf8(), user.toUtf8(), pwd.toUtf8(), port);
    if (ret != 0) {
        qDebug() << "登录失败";
        SGP_DestroyInstance(m_handle);
        m_handle = NULL;
        return false;
    }

    // 打开视频
    SGP_OpenIrVideo(m_handle);

    m_connected = true;
    m_w = 640;
    m_h = 512;
    return true;
}


/*
void SgpDataModel::disconnectCamera()
{
    if (!m_connected || m_handle == 0)
        return;

    SGP_CloseIrVideo(m_handle);
    SGP_Logout(m_handle);
    SGP_UnInitDevice(m_handle);

    m_handle = 0;
    m_connected = false;
    m_tempData.clear();
    m_heatImg = QImage();
    m_w = 0;
    m_h = 0;
}

*/
// 断开相机

void SgpDataModel::disconnectCamera()
{
    if (!m_connected || !m_handle) return;

    SGP_CloseIrVideo(m_handle);
    SGP_Logout(m_handle);
    SGP_DestroyInstance(m_handle);  // 正确销毁

    m_handle = NULL;
    m_connected = false;
}


bool SgpDataModel::isConnected() const
{
    return m_connected;
}

// 取一帧：温度矩阵 + 热图（640×512）
bool SgpDataModel::updateFrame()
{
    if (!m_connected || m_handle == 0)
        return false;

    // 1. 获取 640×512 原始温度数据（唯一正确接口）
    int size = 640 * 512;
    m_tempData.resize(size);
    int ret = SGP_GetImageTemps(m_handle, m_tempData.data(), size, 1);

    if (ret != SGP_OK) {
        qWarning() << "获取温度数据失败";
        return false;
    }

    // 这里不再调用 SGP_GetHeatMap！因为它是保存文件用的，不是取数据用的
    m_heatImg = createHeatMapFromTemp(m_tempData, 640, 512);

    emit dataChanged(index(0,0), index(m_h-1, m_w-1));
    return true;
}

QImage SgpDataModel::heatMap() const
{
    return m_heatImg;
}

bool SgpDataModel::saveHeatMapToFile(const QString& path)
{
    if (!m_connected || m_handle == 0)
        return false;

    // 这才是正确用法！第二个参数是 文件路径！
    return SGP_GetHeatMap(m_handle, path.toUtf8().constData()) == SGP_OK;
}
// 保存原始温度数据 -> .raw 二进制（640×512 热像仪原厂格式）
bool SgpDataModel::saveRawTempCsv(const QString& path)
{
    // 必须是640*512原始数据才允许保存
    if (m_w != 640 || m_h != 512 || m_tempData.size() < 640*512)
        return false;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;

    // 直接写入原始 float 温度矩阵（和相机输出一模一样）
    f.write((const char*)m_tempData.constData(), m_tempData.size() * sizeof(float));

    f.close();
    return true;
}

int SgpDataModel::rowCount(const QModelIndex&) const
{
    return m_h;
}

int SgpDataModel::columnCount(const QModelIndex&) const
{
    return m_w;
}

QVariant SgpDataModel::data(const QModelIndex& index, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();

    int x = index.column();
    int y = index.row();
    if (x < 0 || y < 0 || x >= 640 || y >= 512)
        return 0.0f;

    return QString::asprintf("%.2f", m_tempData[y * 640 + x]);
}