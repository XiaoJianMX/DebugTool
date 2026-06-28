/**
 * @file communicationmanager.h
 * @brief 通信管理器：统一调度当前激活的协议实现并维护收发计数
 */

#pragma once

#include "icommunication.h"

#include <QObject>
#include <QPointer>

/**
 * @class CommunicationManager
 * @brief 全局唯一的通信调度器（单例）
 *
 * 职责：
 * - 持有当前激活的 ICommunication 派生实例，转发其数据/状态/错误信号。
 * - 累计 RX/TX 字节数，提供 ResetCounter 供"清除日志"使用。
 * - 屏蔽掉 worker 切换时的旧信号，避免 UI 收到残留通知。
 *
 * 使用方式：
 * @code
 *     CommunicationManager::Instance()->SetActiveWorker(worker);
 *     CommunicationManager::Instance()->OpenCurrent(config);
 *     CommunicationManager::Instance()->Send(data);
 * @endcode
 */
class CommunicationManager : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 获取单例对象
     * @return 全局唯一的管理器指针
     */
    static CommunicationManager* Instance();

    /**
     * @brief 切换当前激活的协议实现
     *
     * 切换前会断开旧 worker 的所有信号连接，确保不会向 UI 发出残留事件。
     * @param worker 新的协议实现指针，传入 nullptr 表示清空
     */
    void SetActiveWorker(ICommunication* worker);

    /**
     * @brief 获取当前激活的协议实现
     * @return 当前 worker 指针，可能为 nullptr
     */
    ICommunication* GetActiveWorker() const;

    /**
     * @brief 打开当前 worker（透传 Open）
     * @param config 协议配置
     * @return true 启动成功
     */
    bool OpenCurrent(const QVariantMap& config);

    /**
     * @brief 关闭当前 worker（透传 Close）
     */
    void CloseCurrent();

    /**
     * @brief 发送数据（透传 SendData）
     * @param data 待发送字节
     * @return true 写入底层缓冲成功
     */
    bool Send(const QByteArray& data);

    /**
     * @brief 获取累计接收字节数
     */
    qint64 GetRxBytes() const;

    /**
     * @brief 获取累计发送字节数
     */
    qint64 GetTxBytes() const;

    /**
     * @brief 清零收发计数并广播一次 SigCounterChanged(0, 0)
     */
    void ResetCounter();

signals:
    /** @brief 透传自当前 worker 的数据信号 */
    void SigDataReceived(const QByteArray& data, const QString& fromInfo);
    /** @brief 透传自当前 worker 的状态信号 */
    void SigStateChanged(ICommunication::State state);
    /** @brief 透传自当前 worker 的错误信号 */
    void SigErrorOccurred(const QString& errorMsg);
    /** @brief 收发计数变化信号（接收/发送累计） */
    void SigCounterChanged(qint64 rx, qint64 tx);

private slots:
    /**
     * @brief 处理 worker 数据到达：累计 RX 字节并向 UI 广播
     */
    void SlotOnDataReceived(const QByteArray& data, const QString& fromInfo);

    /**
     * @brief 处理 worker 发送完成：累计 TX 字节并广播
     */
    void SlotOnBytesSent(qint64 bytes);

    /**
     * @brief 透传状态变化信号
     */
    void SlotOnStateChanged(ICommunication::State state);

    /**
     * @brief 透传错误信号
     */
    void SlotOnErrorOccurred(const QString& errorMsg);

private:
    /**
     * @brief 私有构造，保证单例语义
     */
    explicit CommunicationManager(QObject* parent = nullptr);

    /**
     * @brief 析构
     */
    ~CommunicationManager() override;

    /** @brief 当前激活的协议实现（生命周期由调用方负责） */
    ICommunication* m_activeWorker = nullptr;
    /** @brief 累计接收字节数 */
    qint64 m_rxBytes = 0;
    /** @brief 累计发送字节数 */
    qint64 m_txBytes = 0;
};
