/**
 * @file tcpserverworker.h
 * @brief TCP 服务端协议实现
 *
 * 支持：
 * - 多客户端并发管理
 * - 广播发送与按客户端 ID 定向发送
 * - 客户端列表（QStringList）供 UI 渲染目标下拉框
 *
 * 配置（QVariantMap 键）：
 * - "address" QString 监听地址，"0.0.0.0" 表示所有接口，默认 Any
 * - "port"    quint16 监听端口
 * - "maxConnections" int 最大并发客户端数（0 = 不限）
 */

#pragma once

#include "core/icommunication.h"

#include <QList>
#include <QSet>
#include <QStringList>

class QTcpServer;
class QTcpSocket;

class TcpServerWorker : public ICommunication
{
    Q_OBJECT

public:
    explicit TcpServerWorker(QObject* parent = nullptr);
    ~TcpServerWorker() override;

    // ICommunication
    bool Open(const QVariantMap& config) override;
    void Close() override;
    bool SendData(const QByteArray& data) override;
    State GetState() const override;
    QString GetTypeName() const override;

    // TCP Server 专属能力
    /**
     * @brief 获取已连接客户端的展示列表，格式 "ip:port"
     */
    QStringList GetClientList() const;

    /**
     * @brief 向指定客户端 ID 发送数据
     * @param clientId 由 GetClientList 返回的 id
     * @param data    待发送字节
     * @return true 成功写入该 socket 缓冲
     */
    bool SendToClient(const QString& clientId, const QByteArray& data);

    /**
     * @brief 主动断开某个客户端
     */
    void DisconnectClient(const QString& clientId);

signals:
    /** @brief 新客户端接入 */
    void SigClientConnected(const QString& clientId);
    /** @brief 客户端断开 */
    void SigClientDisconnected(const QString& clientId);
    /** @brief 客户端列表已变化（增/删） */
    void SigClientListChanged(const QStringList& clients);

private slots:
    void SlotNewConnection();
    void SlotClientDisconnected();
    void SlotReadyRead();
    void SlotSocketError();

private:
    /**
     * @brief 客户端 ID 与 socket 的双向定位
     */
    static QString MakeClientId(QTcpSocket* socket);

    /**
     * @brief 客户端列表变化时统一广播
     */
    void NotifyClientListChanged();

    /**
     * @brief 关闭所有连接并清理
     */
    void CleanupAllClients();

    /** @brief QTcpServer 实例（owned） */
    QTcpServer* m_server = nullptr;
    /** @brief 所有当前已连接 socket（owned） */
    QList<QTcpSocket*> m_clients;
    /** @brief 当前状态 */
    State m_state = State::Disconnected;
    /** @brief 最大连接数限制（0 = 不限） */
    int m_maxConnections = 0;
};
