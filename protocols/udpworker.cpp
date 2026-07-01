/**
* @file udpworker.cpp
* @brief UdpWorker 实现
*/

#include "udpworker.h"

#include <QHostAddress>
#include <QUdpSocket>

UdpWorker::UdpWorker(QObject* parent)
    : ICommunication(parent)
    , m_socket(new QUdpSocket(this))
{
    connect(m_socket, &QUdpSocket::readyRead,
            this, &UdpWorker::SlotReadyRead);
    connect(m_socket, &QUdpSocket::errorOccurred,
            this, &UdpWorker::SlotError);
}

UdpWorker::~UdpWorker()
{
    Close();
}

/**
 * @brief 绑定本地端口（Open 语义）
 *
 * - 已绑定 → 视为成功
 * - ApplyConfig 失败 → Error
 * - bind 失败 → Error + 错误信息
 */
bool UdpWorker::Open(const QVariantMap& config)
{
    if (m_state == State::Connected)
    {
        return true;
    }

    if (!ApplyConfig(config))
    {
        return false;
    }

    m_state = State::Connecting;
    emit SigStateChanged(m_state);

    const QString localAddr = config.value(QStringLiteral("localAddress"),
                                           QStringLiteral("0.0.0.0")).toString();
    const quint16 localPort = static_cast<quint16>(
        config.value(QStringLiteral("localPort"), 0).toUInt());

    const QHostAddress addr(localAddr.isEmpty() ? QStringLiteral("0.0.0.0")
                                                : localAddr);
    if (!m_socket->bind(addr, localPort))
    {
        m_state = State::Error;
        const QString err = m_socket->errorString();
        emit SigErrorOccurred(QStringLiteral("UDP 绑定失败：%1").arg(err));
        emit SigStateChanged(m_state);
        return false;
    }

    // 加入多播组（如配置要求）
    if (!m_multicastAddress.isEmpty())
    {
        const QHostAddress group(m_multicastAddress);
        if (!m_socket->joinMulticastGroup(group))
        {
            m_socket->abort();
            m_state = State::Error;
            emit SigErrorOccurred(
                QStringLiteral("加入多播组失败：%1").arg(m_multicastAddress));
            emit SigStateChanged(m_state);
            return false;
        }
    }

    m_state = State::Connected;
    emit SigStateChanged(m_state);
    emit SigBoundStateChanged(true);
    return true;
}

/**
 * @brief 解除绑定并离开多播组
 */
void UdpWorker::Close()
{
    if (m_socket != nullptr)
    {
        LeaveMulticast();
        if (m_socket->state() != QAbstractSocket::UnconnectedState)
        {
            m_socket->close();
        }
    }
    if (m_state != State::Disconnected)
    {
        m_state = State::Disconnected;
        emit SigStateChanged(m_state);
    }
    emit SigBoundStateChanged(false);
}

/**
 * @brief 发送数据到默认远端
 */
bool UdpWorker::SendData(const QByteArray& data)
{
    if (m_state != State::Connected)
    {
        emit SigErrorOccurred(QStringLiteral("UDP 未绑定，无法发送"));
        return false;
    }
    return SendTo(m_remoteAddress, m_remotePort, data);
}

/**
 * @brief 当前状态
 */
UdpWorker::State UdpWorker::GetState() const
{
    return m_state;
}

/**
 * @brief 协议显示名
 */
QString UdpWorker::GetTypeName() const
{
    return QStringLiteral("UDP");
}

/**
 * @brief 是否已绑定
 */
bool UdpWorker::IsBound() const
{
    return m_socket != nullptr
           && m_socket->state() == QAbstractSocket::BoundState;
}

/**
 * @brief 本地信息
 */
QString UdpWorker::GetLocalInfo() const
{
    if (m_socket == nullptr
        || m_socket->state() != QAbstractSocket::BoundState)
    {
        return QString();
    }
    return QStringLiteral("%1:%2")
        .arg(m_socket->localAddress().toString())
        .arg(m_socket->localPort());
}

/**
 * @brief 默认远端
 */
QString UdpWorker::GetRemoteInfo() const
{
    return QStringLiteral("%1:%2").arg(m_remoteAddress).arg(m_remotePort);
}

/**
 * @brief 向指定目标发送
 */
bool UdpWorker::SendTo(const QString& address, quint16 port, const QByteArray& data)
{
    if (m_socket == nullptr) return false;
    const QHostAddress addr(address);
    if (addr.isNull() && address != QStringLiteral("255.255.255.255"))
    {
        emit SigErrorOccurred(QStringLiteral("目标地址无效：%1").arg(address));
        return false;
    }
    if (port == 0)
    {
        emit SigErrorOccurred(QStringLiteral("目标端口无效：%1").arg(port));
        return false;
    }
    const qint64 n = m_socket->writeDatagram(data, addr, port);
    if (n != data.size())
    {
        emit SigErrorOccurred(
            QStringLiteral("UDP 发送失败：%1").arg(m_socket->errorString()));
        return false;
    }
    emit SigBytesSent(data.size());
    return true;
}

/**
 * @brief 收到数据报
 */
void UdpWorker::SlotReadyRead()
{
    if (m_socket == nullptr) return;
    while (m_socket->hasPendingDatagrams())
    {
        QByteArray data;
        data.resize(static_cast<int>(m_socket->pendingDatagramSize()));
        QHostAddress from;
        quint16 fromPort = 0;
        const qint64 n = m_socket->readDatagram(data.data(), data.size(),
                                                &from, &fromPort);
        if (n <= 0) continue;
        data.resize(static_cast<int>(n));
        const QString fromInfo = QStringLiteral("%1:%2")
                                     .arg(from.toString())
                                     .arg(fromPort);
        emit SigDataReceived(data, fromInfo);
    }
}

/**
 * @brief Socket 错误
 */
void UdpWorker::SlotError()
{
    if (m_socket == nullptr) return;
    const QString err = m_socket->errorString();
    emit SigErrorOccurred(QStringLiteral("UDP 错误：%1").arg(err));
    if (m_socket->state() != QAbstractSocket::BoundState
        && m_state == State::Connected)
    {
        m_state = State::Error;
        emit SigStateChanged(m_state);
    }
}

/**
 * @brief 解析并应用配置
 */
bool UdpWorker::ApplyConfig(const QVariantMap& config)
{
    m_remoteAddress = config.value(QStringLiteral("remoteAddress"),
                                   QStringLiteral("127.0.0.1")).toString();
    m_remotePort = static_cast<quint16>(
        config.value(QStringLiteral("remotePort"), 9999).toUInt());
    m_enableBroadcast = config.value(QStringLiteral("enableBroadcast"),
                                     false).toBool();
    m_multicastAddress = config.value(QStringLiteral("multicastAddress"))
                              .toString();
    m_ttl = config.value(QStringLiteral("ttl"), 64).toInt();

    if (m_remoteAddress.isEmpty() || m_remotePort == 0)
    {
        m_state = State::Error;
        emit SigErrorOccurred(
            QStringLiteral("UDP 远端地址或端口无效：%1:%2")
                .arg(m_remoteAddress).arg(m_remotePort));
        return false;
    }

    // 应用到 socket（即使还没 bind，setOption 也允许）
    if (m_socket != nullptr)
    {
        m_socket->setSocketOption(QAbstractSocket::SendBufferSizeSocketOption, 64 * 1024);
        m_socket->setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption, 64 * 1024);
        // QUdpSocket 没有 setBroadcast，统一在 writeDatagram 之前根据目标地址判定
    }
    return true;
}

/**
 * @brief 离开多播组
 */
void UdpWorker::LeaveMulticast()
{
    if (m_socket == nullptr) return;
    if (!m_multicastAddress.isEmpty())
    {
        const QHostAddress group(m_multicastAddress);
        m_socket->leaveMulticastGroup(group);
    }
    m_multicastAddress.clear();
}
