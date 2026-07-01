/**
 * @file tcpclientworker.cpp
 * @brief TcpClientWorker 实现（升级版：超时 + 退避 + UI 控制）
 */

#include "tcpclientworker.h"

#include <QHostAddress>
#include <QTcpSocket>
#include <QTimer>

TcpClientWorker::TcpClientWorker(QObject* parent)
    : ICommunication(parent)
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
    , m_connectTimeoutTimer(new QTimer(this))
{
    // 重连定时器
    m_reconnectTimer->setSingleShot(true);
    connect(m_reconnectTimer, &QTimer::timeout,
            this, &TcpClientWorker::SlotReconnectTick);

    // 连接超时定时器
    m_connectTimeoutTimer->setSingleShot(true);
    connect(m_connectTimeoutTimer, &QTimer::timeout,
            this, &TcpClientWorker::SlotConnectTimeout);

    // Socket 信号
    connect(m_socket, &QTcpSocket::connected,
            this, &TcpClientWorker::SlotConnected);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &TcpClientWorker::SlotDisconnected);
    connect(m_socket, &QTcpSocket::readyRead,
            this, &TcpClientWorker::SlotReadyRead);
    connect(m_socket, &QAbstractSocket::errorOccurred,
            this, &TcpClientWorker::SlotError);
}

TcpClientWorker::~TcpClientWorker()
{
    // 析构时直接调用非虚实现，绕过虚分派（避免 clang-analyzer 警告）
    CloseImpl();
}

/**
 * @brief 启动连接
 *
 * - 已连接 → 直接成功
 * - 已连接中或等待重连 → 直接返回当前状态
 * - 第一次 → 走完整 Open 流程
 */
bool TcpClientWorker::Open(const QVariantMap& config)
{
    if (m_state == State::Connected)
    {
        return true;
    }
    if (m_state == State::Connecting)
    {
        return false;
    }

    // 若之前是关闭态但保留了配置（重连场景），允许不传 config
    const bool hasConfig = !config.isEmpty();
    if (hasConfig && !ApplyConfig(config))
    {
        return false;
    }
    else if (!hasConfig && (m_address.isEmpty() || m_port == 0))
    {
        emit SigErrorOccurred(QStringLiteral("缺少连接目标地址/端口"));
        return false;
    }

    m_state = State::Connecting;
    emit SigStateChanged(m_state);
    m_socket->connectToHost(m_address, m_port);
    StartConnectTimeout();
    return true;
}

/**
 * @brief 关闭连接并取消所有挂起的定时器
 */
void TcpClientWorker::Close()
{
    CloseImpl();
}

/**
 * @brief 析构/Close 共用的非虚实现
 */
void TcpClientWorker::CloseImpl()
{
    StopConnectTimeout();
    ClearReconnectTimer();
    ResetBackoff();
    if (m_socket != nullptr
        && m_socket->state() != QAbstractSocket::UnconnectedState)
    {
        m_socket->abort();
    }
    if (m_state != State::Disconnected)
    {
        m_state = State::Disconnected;
        emit SigStateChanged(m_state);
    }
    emit SigReconnectStateChanged(false);
}

/**
 * @brief 发送数据
 */
bool TcpClientWorker::SendData(const QByteArray& data)
{
    if (m_state != State::Connected)
    {
        emit SigErrorOccurred(QStringLiteral("客户端未连接，无法发送"));
        return false;
    }
    const qint64 n = m_socket->write(data);
    if (n != data.size())
    {
        emit SigErrorOccurred(QStringLiteral("发送失败：%1").arg(m_socket->errorString()));
        return false;
    }
    emit SigBytesSent(data.size());
    return true;
}

/**
 * @brief 当前状态
 */
TcpClientWorker::State TcpClientWorker::GetState() const
{
    return m_state;
}

/**
 * @brief 协议显示名
 */
QString TcpClientWorker::GetTypeName() const
{
    return QStringLiteral("TCP Client");
}

/**
 * @brief 远端展示
 */
QString TcpClientWorker::GetPeerInfo() const
{
    if (m_socket == nullptr) return QString();
    return QStringLiteral("%1:%2")
        .arg(m_socket->peerAddress().toString())
        .arg(m_socket->peerPort());
}

/**
 * @brief 是否启用了自动重连
 */
bool TcpClientWorker::IsAutoReconnectEnabled() const
{
    return m_autoReconnect;
}

/**
 * @brief 当前是否在等待重连
 */
bool TcpClientWorker::IsReconnectScheduled() const
{
    return m_reconnectTimer->isActive();
}

/**
 * @brief 立即重试一次
 */
void TcpClientWorker::ReconnectNow()
{
    ClearReconnectTimer();
    if (m_state == State::Connected)
    {
        return;
    }
    if (m_address.isEmpty() || m_port == 0)
    {
        emit SigErrorOccurred(QStringLiteral("缺少连接目标地址/端口"));
        return;
    }
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
    {
        m_socket->abort();
    }
    m_state = State::Connecting;
    emit SigStateChanged(m_state);
    m_socket->connectToHost(m_address, m_port);
    StartConnectTimeout();
}

/**
 * @brief 取消挂起的重连
 */
void TcpClientWorker::StopReconnect()
{
    if (m_reconnectTimer->isActive())
    {
        ClearReconnectTimer();
        emit SigReconnectStateChanged(false);
    }
}

/**
 * @brief socket 连接成功
 */
void TcpClientWorker::SlotConnected()
{
    StopConnectTimeout();
    ResetBackoff();
    if (m_reconnectTimer->isActive())
    {
        ClearReconnectTimer();
        emit SigReconnectStateChanged(false);
    }
    m_state = State::Connected;
    emit SigStateChanged(m_state);
}

/**
 * @brief socket 断开
 */
void TcpClientWorker::SlotDisconnected()
{
    StopConnectTimeout();
    const bool wasConnected = (m_state == State::Connected);
    m_state = State::Disconnected;
    emit SigStateChanged(m_state);

    if (m_autoReconnect)
    {
        ScheduleNextReconnect();
    }
    Q_UNUSED(wasConnected);
}

/**
 * @brief 数据到达
 */
void TcpClientWorker::SlotReadyRead()
{
    const QByteArray data = m_socket->readAll();
    if (data.isEmpty()) return;
    emit SigDataReceived(data, GetPeerInfo());
}

/**
 * @brief 套接字错误
 */
void TcpClientWorker::SlotError(QAbstractSocket::SocketError err)
{
    Q_UNUSED(err);
    StopConnectTimeout();
    emit SigErrorOccurred(QStringLiteral("客户端错误：%1").arg(m_socket->errorString()));
    if (m_autoReconnect && m_state == State::Disconnected)
    {
        ScheduleNextReconnect();
    }
}

/**
 * @brief 重连定时器触发
 */
void TcpClientWorker::SlotReconnectTick()
{
    if (m_state == State::Connected)
    {
        return;
    }
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
    {
        m_socket->abort();
    }
    m_state = State::Connecting;
    emit SigStateChanged(m_state);
    m_socket->connectToHost(m_address, m_port);
    StartConnectTimeout();
}

/**
 * @brief 连接超时
 */
void TcpClientWorker::SlotConnectTimeout()
{
    if (m_state != State::Connecting) return;
    emit SigErrorOccurred(QStringLiteral("连接超时（%1 ms）").arg(m_connectTimeoutMs));
    m_socket->abort();
    // abort 会触发 disconnected，从而走 ScheduleNextReconnect（若启用）
}

/**
 * @brief 计算下次重连间隔（指数退避）
 */
void TcpClientWorker::ScheduleNextReconnect()
{
    if (!m_autoReconnect) return;
    if (m_reconnectIntervalMs <= 0) return;

    // 第一次失败用基础间隔，之后每次翻倍
    if (m_currentBackoffMs <= 0)
    {
        m_currentBackoffMs = m_reconnectIntervalMs;
    }
    else
    {
        m_currentBackoffMs = qMin(m_currentBackoffMs * 2, m_reconnectMaxBackoffMs);
    }

    m_reconnectTimer->start(m_currentBackoffMs);
    emit SigReconnectStateChanged(true);
}

/**
 * @brief 清除重连定时器
 */
void TcpClientWorker::ClearReconnectTimer()
{
    if (m_reconnectTimer->isActive())
    {
        m_reconnectTimer->stop();
    }
}

/**
 * @brief 重置退避
 */
void TcpClientWorker::ResetBackoff()
{
    m_currentBackoffMs = 0;
}

/**
 * @brief 启动连接超时
 */
void TcpClientWorker::StartConnectTimeout()
{
    if (m_connectTimeoutMs <= 0) return;
    m_connectTimeoutTimer->start(m_connectTimeoutMs);
}

/**
 * @brief 停止连接超时
 */
void TcpClientWorker::StopConnectTimeout()
{
    if (m_connectTimeoutTimer->isActive())
    {
        m_connectTimeoutTimer->stop();
    }
}

/**
 * @brief 解析并保存配置
 */
bool TcpClientWorker::ApplyConfig(const QVariantMap& config)
{
    m_address = config.value(QStringLiteral("address"), QStringLiteral("127.0.0.1")).toString();
    m_port = config.value(QStringLiteral("port"), 8888).toUInt();
    m_autoReconnect = config.value(QStringLiteral("autoReconnect"), false).toBool();
    m_reconnectIntervalMs = config.value(QStringLiteral("reconnectIntervalMs"), 3000).toInt();
    m_reconnectMaxBackoffMs = config.value(QStringLiteral("reconnectMaxBackoffMs"), 30000).toInt();
    m_connectTimeoutMs = config.value(QStringLiteral("connectTimeoutMs"), 10000).toInt();
    ResetBackoff();

    if (m_address.isEmpty() || m_port == 0)
    {
        const QString msg = QStringLiteral("客户端地址或端口无效：%1:%2").arg(m_address).arg(m_port);
        m_state = State::Error;
        emit SigErrorOccurred(msg);
        return false;
    }
    return true;
}
