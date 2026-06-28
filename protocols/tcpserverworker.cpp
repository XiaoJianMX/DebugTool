/**
 * @file tcpserverworker.cpp
 * @brief TcpServerWorker 实现
 */

#include "tcpserverworker.h"

#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>

TcpServerWorker::TcpServerWorker(QObject* parent)
    : ICommunication(parent)
    , m_server(new QTcpServer(this))
{
    connect(m_server, &QTcpServer::newConnection,
            this, &TcpServerWorker::SlotNewConnection);
}

TcpServerWorker::~TcpServerWorker()
{
    Close();
}

/**
 * @brief 开始监听
 *
 * - "address" 缺省 = "0.0.0.0"
 * - "port" 缺省 = 8888
 * - "maxConnections" 缺省 = 0（不限）
 */
bool TcpServerWorker::Open(const QVariantMap& config)
{
    if (m_state == State::Connected)
    {
        return true;
    }

    const QString address = config.value(QStringLiteral("address"), QStringLiteral("0.0.0.0")).toString();
    const quint16 port = config.value(QStringLiteral("port"), 8888).toUInt();
    m_maxConnections = config.value(QStringLiteral("maxConnections"), 0).toInt();

    QHostAddress bindAddr = QHostAddress::Any;
    if (!address.isEmpty() && address != QStringLiteral("0.0.0.0"))
    {
        bindAddr = QHostAddress(address);
        if (bindAddr.isNull())
        {
            const QString msg = QStringLiteral("监听地址非法：%1").arg(address);
            m_state = State::Error;
            emit SigErrorOccurred(msg);
            return false;
        }
    }

    m_state = State::Connecting;
    if (!m_server->listen(bindAddr, port))
    {
        const QString err = m_server->errorString();
        m_state = State::Error;
        emit SigErrorOccurred(QStringLiteral("监听失败：%1").arg(err));
        return false;
    }

    m_state = State::Connected;
    emit SigStateChanged(m_state);
    return true;
}

/**
 * @brief 关闭监听并断开所有客户端
 */
void TcpServerWorker::Close()
{
    if (m_server != nullptr && m_server->isListening())
    {
        m_server->close();
    }
    CleanupAllClients();
    if (m_state != State::Disconnected)
    {
        m_state = State::Disconnected;
        emit SigStateChanged(m_state);
    }
}

/**
 * @brief 广播：向所有当前客户端发送
 */
bool TcpServerWorker::SendData(const QByteArray& data)
{
    if (m_state != State::Connected)
    {
        emit SigErrorOccurred(QStringLiteral("服务端未监听，无法发送"));
        return false;
    }
    if (m_clients.isEmpty())
    {
        return false;
    }
    bool anyOk = false;
    for (QTcpSocket* sock : std::as_const(m_clients))
    {
        if (sock != nullptr && sock->state() == QAbstractSocket::ConnectedState)
        {
            const qint64 n = sock->write(data);
            if (n == data.size())
            {
                anyOk = true;
            }
        }
    }
    if (anyOk)
    {
        emit SigBytesSent(data.size());
    }
    return anyOk;
}

/**
 * @brief 获取当前状态
 */
TcpServerWorker::State TcpServerWorker::GetState() const
{
    return m_state;
}

/**
 * @brief 协议显示名
 */
QString TcpServerWorker::GetTypeName() const
{
    return QStringLiteral("TCP Server");
}

/**
 * @brief 返回已连接客户端列表
 */
QStringList TcpServerWorker::GetClientList() const
{
    QStringList list;
    list.reserve(m_clients.size());
    for (QTcpSocket* sock : std::as_const(m_clients))
    {
        if (sock != nullptr)
        {
            list.append(MakeClientId(sock));
        }
    }
    return list;
}

/**
 * @brief 向指定客户端发送
 */
bool TcpServerWorker::SendToClient(const QString& clientId, const QByteArray& data)
{
    for (QTcpSocket* sock : std::as_const(m_clients))
    {
        if (sock != nullptr && MakeClientId(sock) == clientId)
        {
            if (sock->state() != QAbstractSocket::ConnectedState)
            {
                return false;
            }
            const qint64 n = sock->write(data);
            if (n != data.size())
            {
                return false;
            }
            emit SigBytesSent(data.size());
            return true;
        }
    }
    return false;
}

/**
 * @brief 主动断开指定客户端
 */
void TcpServerWorker::DisconnectClient(const QString& clientId)
{
    for (QTcpSocket* sock : std::as_const(m_clients))
    {
        if (sock != nullptr && MakeClientId(sock) == clientId)
        {
            sock->disconnectFromHost();
            return;
        }
    }
}

/**
 * @brief 接受新连接，加入 m_clients 并连接信号
 */
void TcpServerWorker::SlotNewConnection()
{
    while (m_server->hasPendingConnections())
    {
        QTcpSocket* sock = m_server->nextPendingConnection();
        if (sock == nullptr) continue;

        if (m_maxConnections > 0 && m_clients.size() >= m_maxConnections)
        {
            // 超出最大连接数：踢掉新连接
            sock->disconnectFromHost();
            sock->deleteLater();
            continue;
        }

        m_clients.append(sock);
        connect(sock, &QTcpSocket::readyRead, this, &TcpServerWorker::SlotReadyRead);
        connect(sock, &QTcpSocket::disconnected, this, &TcpServerWorker::SlotClientDisconnected);
        connect(sock, &QAbstractSocket::errorOccurred, this, &TcpServerWorker::SlotSocketError);

        const QString id = MakeClientId(sock);
        emit SigClientConnected(id);
        NotifyClientListChanged();
    }
}

/**
 * @brief 客户端断开：从列表移除并广播
 */
void TcpServerWorker::SlotClientDisconnected()
{
    auto* sock = qobject_cast<QTcpSocket*>(sender());
    if (sock == nullptr) return;

    const QString id = MakeClientId(sock);
    m_clients.removeAll(sock);
    sock->deleteLater();

    emit SigClientDisconnected(id);
    NotifyClientListChanged();
}

/**
 * @brief 读取数据并透传
 */
void TcpServerWorker::SlotReadyRead()
{
    auto* sock = qobject_cast<QTcpSocket*>(sender());
    if (sock == nullptr) return;

    const QByteArray data = sock->readAll();
    if (data.isEmpty()) return;
    emit SigDataReceived(data, MakeClientId(sock));
}

/**
 * @brief 套接字错误：转成上层错误信号
 */
void TcpServerWorker::SlotSocketError()
{
    auto* sock = qobject_cast<QTcpSocket*>(sender());
    if (sock == nullptr) return;
    emit SigErrorOccurred(QStringLiteral("客户端错误：%1").arg(sock->errorString()));
}

/**
 * @brief 合成客户端展示 ID
 */
QString TcpServerWorker::MakeClientId(QTcpSocket* socket)
{
    if (socket == nullptr) return QString();
    return QStringLiteral("%1:%2")
        .arg(socket->peerAddress().toString())
        .arg(socket->peerPort());
}

/**
 * @brief 广播客户端列表变化
 */
void TcpServerWorker::NotifyClientListChanged()
{
    emit SigClientListChanged(GetClientList());
}

/**
 * @brief 关闭并清理所有客户端
 */
void TcpServerWorker::CleanupAllClients()
{
    for (QTcpSocket* sock : std::as_const(m_clients))
    {
        if (sock == nullptr) continue;
        sock->disconnect(this);
        sock->abort();
        sock->deleteLater();
    }
    m_clients.clear();
    NotifyClientListChanged();
}
