/**
 * @file tcpclientworker.h
 * @brief TCP 客户端协议实现
 *
 * 配置（QVariantMap 键）：
 * - "address" QString 远端 IP / 域名
 * - "port"    quint16 远端端口
 * - "autoReconnect" bool 断开后是否自动重连（默认 false）
 * - "reconnectIntervalMs" int 重连基础间隔（默认 3000ms）
 * - "reconnectMaxBackoffMs" int 退避上限（默认 30000ms）
 * - "connectTimeoutMs" int 连接超时（默认 10000ms，0 = 不超时）
 *
 * 能力：
 * - 异步连接，自动错误透传
 * - 可选自动重连，失败时指数退避（最大 30s）
 * - 连接超时定时器，避免长时间卡在 Connecting
 * - 主动重连（ReconnectNow）与停止重连（StopReconnect）由 UI 控制
 */

#pragma once

#include "core/icommunication.h"

#include <QAbstractSocket>

class QTcpSocket;
class QTimer;

class TcpClientWorker : public ICommunication
{
    Q_OBJECT

public:
    explicit TcpClientWorker(QObject* parent = nullptr);
    ~TcpClientWorker() override;

    // ICommunication
    bool Open(const QVariantMap& config) override;
    void Close() override;
    bool SendData(const QByteArray& data) override;
    State GetState() const override;
    QString GetTypeName() const override;

    // TCP Client 专属能力

    /**
     * @brief 远端展示信息 "ip:port"，未连接时返回空
     */
    QString GetPeerInfo() const;

    /**
     * @brief 是否启用了自动重连
     */
    bool IsAutoReconnectEnabled() const;

    /**
     * @brief 当前是否处于"等待重连"状态
     */
    bool IsReconnectScheduled() const;

    /**
     * @brief UI 调用：强制立即尝试一次重连（不影响 Open 流程）
     *
     * 适用于"网络恢复了，按钮重试"场景。
     */
    void ReconnectNow();

    /**
     * @brief UI 调用：取消任何挂起的重连定时器（但保留配置）
     */
    void StopReconnect();

signals:
    /**
     * @brief 自动重连状态变化（开启 / 取消）
     */
    void SigReconnectStateChanged(bool scheduled);

private slots:
    void SlotConnected();
    void SlotDisconnected();
    void SlotReadyRead();
    void SlotError(QAbstractSocket::SocketError err);
    void SlotReconnectTick();
    void SlotConnectTimeout();

private:
    /**
     * @brief 实际关闭资源（非虚，供析构函数和 Close() 共享）
     */
    void CloseImpl();

    /**
     * @brief 启动 / 停止自动重连定时器（内部统一调用）
     */
    void ScheduleNextReconnect();
    void ClearReconnectTimer();
    void ResetBackoff();

    /**
     * @brief 启动 / 停止连接超时定时器
     */
    void StartConnectTimeout();
    void StopConnectTimeout();

    /**
     * @brief 解析并保存配置
     */
    bool ApplyConfig(const QVariantMap& config);

    /** @brief TCP socket（owned） */
    QTcpSocket* m_socket = nullptr;
    /** @brief 自动重连定时器（owned） */
    QTimer* m_reconnectTimer = nullptr;
    /** @brief 连接超时定时器（owned） */
    QTimer* m_connectTimeoutTimer = nullptr;
    /** @brief 当前状态 */
    State m_state = State::Disconnected;
    /** @brief 远端地址缓存（用于重连） */
    QString m_address;
    /** @brief 远端端口缓存（用于重连） */
    quint16 m_port = 0;
    /** @brief 是否启用自动重连 */
    bool m_autoReconnect = false;
    /** @brief 重连基础间隔（毫秒） */
    int m_reconnectIntervalMs = 3000;
    /** @brief 退避上限（毫秒） */
    int m_reconnectMaxBackoffMs = 30000;
    /** @brief 连接超时（毫秒，0 表示不超时） */
    int m_connectTimeoutMs = 10000;
    /** @brief 当前退避（毫秒，连续失败翻倍，最大到上限） */
    int m_currentBackoffMs = 0;
};
