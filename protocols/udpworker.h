/**
* @file udpworker.h
* @brief UDP 协议实现
*
* UDP 是无连接协议，Open/Close 主要控制本地端口的绑定（bind）。
* 绑定成功后即可向任意目标地址发送数据报，并接收任何发往本端口的数据报。
*
* 配置（QVariantMap 键）：
* - "localAddress"     QString   本地绑定地址，"0.0.0.0" 表示所有接口（默认 Any）
* - "localPort"        quint16   本地绑定端口（0 表示由系统分配，默认 0）
* - "remoteAddress"    QString   默认远端 IP / 域名（默认 127.0.0.1）
* - "remotePort"       quint16   默认远端端口（默认 9999）
* - "enableBroadcast"  bool      是否启用广播（255.255.255.255）
* - "joinMulticast"    bool      是否加入多播组（"multicastAddress" 必须提供）
* - "multicastAddress" QString   多播组地址（224.0.0.0 ~ 239.255.255.255）
* - "ttl"              int       发送 TTL（默认 64）
*
* 能力：
* - 绑定本地端口（Open = bind；Close = unbind + 离开多播组）
* - 通用发送（SendData）：使用默认远端
* - 定向发送（SendTo）：临时指定目标（不影响默认远端）
* - 收到数据报时附带 fromInfo = "ip:port"
* - 状态机：绑定中 / 已绑定 / 错误
*
* @note 关闭后所有未读 datagram 会丢失；状态机语义上"Connected"映射为"已绑定"。
*/

#pragma once

#include "core/icommunication.h"

#include <QByteArray>
#include <QString>

class QUdpSocket;

class UdpWorker : public ICommunication
{
    Q_OBJECT

public:
    explicit UdpWorker(QObject* parent = nullptr);
    ~UdpWorker() override;

    // ICommunication
    bool Open(const QVariantMap& config) override;
    void Close() override;
    bool SendData(const QByteArray& data) override;
    State GetState() const override;
    QString GetTypeName() const override;

    // UDP 专属能力

    /**
     * @brief 是否已绑定本地端口
     */
    bool IsBound() const;

    /**
     * @brief 当前本地绑定信息 "addr:port"，未绑定时返回空
     */
    QString GetLocalInfo() const;

    /**
     * @brief 默认远端信息 "addr:port"
     */
    QString GetRemoteInfo() const;

    /**
     * @brief 临时向指定目标发送（不修改默认远端）
     * @param address 目标 IP / 域名
     * @param port    目标端口
     * @param data    待发送字节
     * @return true 写入 socket 成功
     */
    bool SendTo(const QString& address, quint16 port, const QByteArray& data);

signals:
    /**
     * @brief 绑定状态变化（仅在 Open/Close 路径触发，方便 UI 提示）
     */
    void SigBoundStateChanged(bool bound);

private slots:
    void SlotReadyRead();
    void SlotError();

private:
    /**
     * @brief 把 QVariantMap 应用到 QUdpSocket
     */
    bool ApplyConfig(const QVariantMap& config);

    /**
     * @brief 离开任何已加入的多播组
     */
    void LeaveMulticast();

    /** @brief QUdpSocket 实例（owned） */
    QUdpSocket* m_socket = nullptr;

    /** @brief 当前状态 */
    State m_state = State::Disconnected;

    /** @brief 默认远端地址 */
    QString m_remoteAddress = QStringLiteral("127.0.0.1");
    /** @brief 默认远端端口 */
    quint16 m_remotePort = 9999;

    /** @brief 是否启用了广播 */
    bool m_enableBroadcast = false;
    /** @brief 多播组地址（仅在 bind 时使用） */
    QString m_multicastAddress;
    /** @brief 发送 TTL */
    int m_ttl = 64;
};
