/**
 * @file serialworker.cpp
 * @brief SerialWorker 实现
 */

#include "serialworker.h"

#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTimer>

SerialWorker::SerialWorker(QObject* parent)
    : ICommunication(parent)
    , m_serial(new QSerialPort(this))
{
    connect(m_serial, &QSerialPort::readyRead,
            this, &SerialWorker::SlotReadyRead);
    connect(m_serial, &QSerialPort::errorOccurred,
            this, &SerialWorker::SlotError);

    WatchSystemPorts();
}

SerialWorker::~SerialWorker()
{
    Close();
}

/**
 * @brief 打开串口
 */
bool SerialWorker::Open(const QVariantMap& config)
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
    if (!m_serial->open(QIODevice::ReadWrite))
    {
        m_lastError = m_serial->errorString();
        m_state = State::Error;
        emit SigErrorOccurred(QStringLiteral("打开串口失败：%1").arg(m_lastError));
        emit SigStateChanged(m_state);
        return false;
    }

    m_state = State::Connected;
    emit SigStateChanged(m_state);
    return true;
}

/**
 * @brief 关闭串口
 */
void SerialWorker::Close()
{
    if (m_serial->isOpen())
    {
        m_serial->close();
    }
    if (m_state != State::Disconnected)
    {
        m_state = State::Disconnected;
        emit SigStateChanged(m_state);
    }
}

/**
 * @brief 发送数据
 */
bool SerialWorker::SendData(const QByteArray& data)
{
    if (m_state != State::Connected)
    {
        emit SigErrorOccurred(QStringLiteral("串口未打开，无法发送"));
        return false;
    }
    const qint64 n = m_serial->write(data);
    if (n != data.size())
    {
        m_lastError = m_serial->errorString();
        emit SigErrorOccurred(QStringLiteral("发送失败：%1").arg(m_lastError));
        return false;
    }
    emit SigBytesSent(data.size());
    return true;
}

/**
 * @brief 当前状态
 */
SerialWorker::State SerialWorker::GetState() const
{
    return m_state;
}

/**
 * @brief 协议显示名
 */
QString SerialWorker::GetTypeName() const
{
    return QStringLiteral("Serial");
}

/**
 * @brief 枚举系统可用串口
 */
QStringList SerialWorker::GetAvailablePorts()
{
    QStringList list;
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo& info : ports)
    {
        list.append(info.portName());
    }
    return list;
}

/**
 * @brief 串口是否打开
 */
bool SerialWorker::IsOpen() const
{
    return m_serial != nullptr && m_serial->isOpen();
}

/**
 * @brief 当前串口名
 */
QString SerialWorker::GetPortName() const
{
    return m_serial != nullptr ? m_serial->portName() : QString();
}

/**
 * @brief 最近一次错误
 */
QString SerialWorker::GetSystemErrorString() const
{
    return m_lastError;
}

/**
 * @brief 数据到达
 */
void SerialWorker::SlotReadyRead()
{
    const QByteArray data = m_serial->readAll();
    if (data.isEmpty()) return;
    emit SigDataReceived(data, m_serial->portName());
}

/**
 * @brief 串口错误
 */
void SerialWorker::SlotError()
{
    m_lastError = m_serial->errorString();
    emit SigErrorOccurred(QStringLiteral("串口错误：%1").arg(m_lastError));
    if (m_serial->isOpen() == false && m_state == State::Connected)
    {
        m_state = State::Error;
        emit SigStateChanged(m_state);
    }
}

/**
 * @brief 把 QVariantMap 应用到 QSerialPort
 */
bool SerialWorker::ApplyConfig(const QVariantMap& config)
{
    const QString portName = config.value(QStringLiteral("portName")).toString();
    if (portName.isEmpty())
    {
        m_state = State::Error;
        emit SigErrorOccurred(QStringLiteral("未指定串口名"));
        return false;
    }

    m_serial->setPortName(portName);
    m_serial->setBaudRate(config.value(QStringLiteral("baudRate"), 9600).toInt());
    m_serial->setDataBits(static_cast<QSerialPort::DataBits>(
        config.value(QStringLiteral("dataBits"), 8).toInt()));
    m_serial->setParity(static_cast<QSerialPort::Parity>(
        config.value(QStringLiteral("parity"), 0).toInt()));
    m_serial->setStopBits(static_cast<QSerialPort::StopBits>(
        config.value(QStringLiteral("stopBits"), 1).toInt()));
    m_serial->setFlowControl(static_cast<QSerialPort::FlowControl>(
        config.value(QStringLiteral("flowControl"), 0).toInt()));

    // 保存 DTR/RTS 选项，Open 成功后再设置
    const bool dtrOn = config.value(QStringLiteral("dtrOn"), true).toBool();
    const bool rtsOn = config.value(QStringLiteral("rtsOn"), true).toBool();

    // QSerialPort 没有 set-on-open 钩子，Open 成功后再应用 DTR/RTS
    if (m_serial->open(QIODevice::ReadWrite))
    {
        m_serial->setDataTerminalReady(dtrOn);
        m_serial->setRequestToSend(rtsOn);
        m_serial->close();  // 临时打开只是为了应用设置，真正打开交给 Open
    }

    return true;
}

/**
 * @brief 监听系统串口热插拔事件
 *
 * 使用 2s 周期的 QTimer 轮询 availablePorts，差异时广播。
 * 跨平台最低成本方案。开销很低（每次仅枚举一次系统端口）。
 */
void SerialWorker::WatchSystemPorts()
{
    auto* timer = new QTimer(this);
    timer->setInterval(2000);
    QStringList lastList = GetAvailablePorts();
    emit SigPortListChanged(lastList);

    connect(timer, &QTimer::timeout, this, [this, lastList]() mutable {
        const QStringList current = GetAvailablePorts();
        if (current != lastList)
        {
            lastList = current;
            emit SigPortListChanged(current);
        }
    });
    timer->start();
}
