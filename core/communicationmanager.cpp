/**
 * @file communicationmanager.cpp
 * @brief CommunicationManager 单例实现
 */

#include "communicationmanager.h"

/**
 * @brief 静态局部变量实现线程安全单例
 */
CommunicationManager* CommunicationManager::Instance()
{
    static CommunicationManager instance;
    return &instance;
}

/**
 * @brief 构造管理器对象
 */
CommunicationManager::CommunicationManager(QObject* parent)
    : QObject(parent)
{
}

/**
 * @brief 析构
 */
CommunicationManager::~CommunicationManager()
{
}

/**
 * @brief 切换 worker 并重建信号连接
 *
 * 若新旧 worker 相同则直接返回，避免重复连接。
 * 切换前断开旧 worker 的所有信号，防止切换瞬间的旧事件继续冒泡到 UI。
 */
void CommunicationManager::SetActiveWorker(ICommunication* worker)
{
    if (m_activeWorker == worker)
    {
        return;
    }

    if (m_activeWorker != nullptr)
    {
        // 断开旧 worker 与本对象的所有连接，避免切换瞬间残留事件触发 UI
        m_activeWorker->disconnect(this);
    }

    m_activeWorker = worker;

    if (m_activeWorker != nullptr)
    {
        // 将 worker 的事件转发到本对象，再由本对象统一向 UI 广播
        connect(m_activeWorker, &ICommunication::SigDataReceived,
                this, &CommunicationManager::SlotOnDataReceived);
        connect(m_activeWorker, &ICommunication::SigBytesSent,
                this, &CommunicationManager::SlotOnBytesSent);
        connect(m_activeWorker, &ICommunication::SigStateChanged,
                this, &CommunicationManager::SlotOnStateChanged);
        connect(m_activeWorker, &ICommunication::SigErrorOccurred,
                this, &CommunicationManager::SlotOnErrorOccurred);
    }
}

/**
 * @brief 获取当前激活的 worker 指针
 */
ICommunication* CommunicationManager::GetActiveWorker() const
{
    return m_activeWorker;
}

/**
 * @brief 透传 Open 调用，无 worker 时发出错误信号
 */
bool CommunicationManager::OpenCurrent(const QVariantMap& config)
{
    if (m_activeWorker == nullptr)
    {
        emit SigErrorOccurred(QStringLiteral("未选择有效通信实例"));
        return false;
    }
    return m_activeWorker->Open(config);
}

/**
 * @brief 透传 Close 调用，对 nullptr 安全
 */
void CommunicationManager::CloseCurrent()
{
    if (m_activeWorker != nullptr)
    {
        m_activeWorker->Close();
    }
}

/**
 * @brief 透传 SendData 调用，无 worker 时发出错误信号
 */
bool CommunicationManager::Send(const QByteArray& data)
{
    if (m_activeWorker == nullptr)
    {
        emit SigErrorOccurred(QStringLiteral("通信未就绪，无法发送"));
        return false;
    }
    return m_activeWorker->SendData(data);
}

/**
 * @brief 获取累计 RX 字节
 */
qint64 CommunicationManager::GetRxBytes() const
{
    return m_rxBytes;
}

/**
 * @brief 获取累计 TX 字节
 */
qint64 CommunicationManager::GetTxBytes() const
{
    return m_txBytes;
}

/**
 * @brief 清零收发计数，并主动广播一次 SigCounterChanged(0, 0)
 *
 * 主动广播的原因：UI 上 RX/TX 标签只在变化时被刷新，清除日志时也应当同步刷新。
 */
void CommunicationManager::ResetCounter()
{
    m_rxBytes = 0;
    m_txBytes = 0;
    emit SigCounterChanged(m_rxBytes, m_txBytes);
}

/**
 * @brief 累计接收字节并向 UI 透传
 */
void CommunicationManager::SlotOnDataReceived(const QByteArray& data, const QString& fromInfo)
{
    m_rxBytes += data.size();
    emit SigDataReceived(data, fromInfo);
    emit SigCounterChanged(m_rxBytes, m_txBytes);
}

/**
 * @brief 累计发送字节并广播
 */
void CommunicationManager::SlotOnBytesSent(qint64 bytes)
{
    m_txBytes += bytes;
    emit SigCounterChanged(m_rxBytes, m_txBytes);
}

/**
 * @brief 透传状态变化
 */
void CommunicationManager::SlotOnStateChanged(ICommunication::State state)
{
    emit SigStateChanged(state);
}

/**
 * @brief 透传错误信号
 */
void CommunicationManager::SlotOnErrorOccurred(const QString& errorMsg)
{
    emit SigErrorOccurred(errorMsg);
}
