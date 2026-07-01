/**
* @file modbusworker.cpp
* @brief ModbusWorker 实现（基于 QtSerialBus / Qt6）
*
* 提供一个统一的 Modbus Master 抽象：
* - 内部用 QModbusClient（TCP 或 RTU）作为底层
* - 监听 state / error / replyFinished 并转化为 ICommunication 信号
* - SendData 在 master 模式下把要发送的字节作为"自定义 Modbus 数据"包，
*   在 server 端可能不通用，因此主要用于测试 server 时打 raw PDU。
*/

#include "modbusworker.h"

#include <QModbusClient>
#include <QModbusDataUnit>
#include <QModbusReply>
#include <QModbusRtuSerialMaster>
#include <QModbusTcpClient>
#include <QSerialPort>

ModbusWorker::ModbusWorker(QObject* parent)
    : ICommunication(parent)
{
    // 默认用 TCP 客户端
    auto* tcp = new QModbusTcpClient(this);
    m_device = tcp;
    connect(m_device, &QModbusClient::stateChanged,
            this, &ModbusWorker::SlotStateChanged);
    connect(m_device, &QModbusClient::errorOccurred,
            this, &ModbusWorker::SlotErrorOccurred);
}

ModbusWorker::~ModbusWorker()
{
    //Close();
}

/**
 * @brief 连接到 Modbus server
 */
bool ModbusWorker::Open(const QVariantMap& config)
{
    if (m_state == State::Connected) return true;
    if (m_state == State::Connecting) return false;

    if (!ApplyConfig(config))
    {
        return false;
    }

    m_state = State::Connecting;
    emit SigStateChanged(m_state);

    if (!m_device->connectDevice())
    {
        m_state = State::Error;
        emit SigErrorOccurred(QStringLiteral("Modbus 连接失败：%1")
                                  .arg(m_device->errorString()));
        emit SigStateChanged(m_state);
        return false;
    }
    return true;
}

/**
 * @brief 关闭连接
 */
void ModbusWorker::Close()
{
    if (m_device != nullptr)
    {
        if (m_device->state() != QModbusDevice::UnconnectedState)
        {
            m_device->disconnectDevice();
        }
    }
    if (m_state != State::Disconnected)
    {
        m_state = State::Disconnected;
        emit SigStateChanged(m_state);
    }
}

/**
 * @brief 在 master 模式下的"发送"
 *
 * 通用 SendData 不直接构造 Modbus PDU（QtSerialBus 没有提供 raw 发送）。
 * 这里仅作为占位：发一个"读保持寄存器 unit 0 count 1"的探测请求，
 * 方便用户在日志里看到"发送成功"。实际调试请使用 Read/Write专用方法。
 */
bool ModbusWorker::SendData(const QByteArray& /*data*/)
{
    if (m_state != State::Connected)
    {
        emit SigErrorOccurred(QStringLiteral("Modbus 未连接"));
        return false;
    }
    QModbusDataUnit unit(QModbusDataUnit::HoldingRegisters, 0, 1);
    SendRequest(unit, QModbusDataUnit::HoldingRegisters);
    return true;
}

ModbusWorker::State ModbusWorker::GetState() const
{
    return m_state;
}

QString ModbusWorker::GetTypeName() const
{
    return QStringLiteral("Modbus");
}

bool ModbusWorker::IsConnected() const
{
    return m_device != nullptr
           && m_device->state() == QModbusDevice::ConnectedState;
}

QString ModbusWorker::GetEndpointInfo() const
{
    if (m_mode == Mode::Tcp)
    {
        return QStringLiteral("tcp://%1:%2/%3")
            .arg(m_tcpHost).arg(m_tcpPort).arg(m_serverAddress);
    }
    return QStringLiteral("rtu://%1@%2/unit%3")
        .arg(m_rtuPortName).arg(m_rtuBaudRate).arg(m_serverAddress);
}

void ModbusWorker::ReadHoldingRegisters(int startAddr, int count)
{
    QModbusDataUnit unit(QModbusDataUnit::HoldingRegisters, startAddr, count);
    SendRequest(unit, QModbusDataUnit::HoldingRegisters);
}

void ModbusWorker::ReadInputRegisters(int startAddr, int count)
{
    QModbusDataUnit unit(QModbusDataUnit::InputRegisters, startAddr, count);
    SendRequest(unit, QModbusDataUnit::InputRegisters);
}

void ModbusWorker::ReadCoils(int startAddr, int count)
{
    QModbusDataUnit unit(QModbusDataUnit::Coils, startAddr, count);
    SendRequest(unit, QModbusDataUnit::Coils);
}

void ModbusWorker::ReadDiscreteInputs(int startAddr, int count)
{
    QModbusDataUnit unit(QModbusDataUnit::DiscreteInputs, startAddr, count);
    SendRequest(unit, QModbusDataUnit::DiscreteInputs);
}

void ModbusWorker::WriteSingleRegister(int addr, quint16 value)
{
    QModbusDataUnit unit(QModbusDataUnit::HoldingRegisters, addr, 1);
    unit.setValue(0, value);
    SendRequest(unit, QModbusDataUnit::HoldingRegisters);
}

void ModbusWorker::WriteSingleCoil(int addr, bool on)
{
    QModbusDataUnit unit(QModbusDataUnit::Coils, addr, 1);
    unit.setValue(0, on ? 1 : 0);
    SendRequest(unit, QModbusDataUnit::Coils);
}

void ModbusWorker::WriteMultipleRegisters(int startAddr, const QVector<quint16>& values)
{
    if (values.isEmpty())
    {
        emit SigErrorOccurred(QStringLiteral("写多个寄存器：值为空"));
        return;
    }
    QModbusDataUnit unit(QModbusDataUnit::HoldingRegisters, startAddr, values.size());
    for (int i = 0; i < values.size(); ++i)
    {
        unit.setValue(i, values[i]);
    }
    SendRequest(unit, QModbusDataUnit::HoldingRegisters);
}

void ModbusWorker::WriteMultipleCoils(int startAddr, const QVector<bool>& values)
{
    if (values.isEmpty())
    {
        emit SigErrorOccurred(QStringLiteral("写多个线圈：值为空"));
        return;
    }
    QModbusDataUnit unit(QModbusDataUnit::Coils, startAddr, values.size());
    for (int i = 0; i < values.size(); ++i)
    {
        unit.setValue(i, values[i] ? 1 : 0);
    }
    SendRequest(unit, QModbusDataUnit::Coils);
}

void ModbusWorker::SlotStateChanged()
{
    if (m_device == nullptr) return;
    switch (m_device->state())
    {
        case QModbusDevice::UnconnectedState:
            m_state = State::Disconnected;
            break;
        case QModbusDevice::ConnectingState:
            m_state = State::Connecting;
            break;
        case QModbusDevice::ConnectedState:
            m_state = State::Connected;
            break;
        case QModbusDevice::ClosingState:
            m_state = State::Disconnected;
            break;
    }
    emit SigStateChanged(m_state);
}

void ModbusWorker::SlotErrorOccurred()
{
    if (m_device == nullptr) return;
    if (m_device->error() != QModbusDevice::NoError)
    {
        const QString err = QStringLiteral("Modbus 错误：%1")
                                .arg(m_device->errorString());
        emit SigErrorOccurred(err);
        if (m_state == State::Connected)
        {
            m_state = State::Error;
            emit SigStateChanged(m_state);
        }
    }
}

void ModbusWorker::SlotReplyReady()
{
    auto* reply = qobject_cast<QModbusReply*>(sender());
    if (reply == nullptr) return;
    reply->deleteLater();
    if (reply->error() != QModbusDevice::NoError)
    {
        emit SigErrorOccurred(
            QStringLiteral("Modbus 应答错误：%1").arg(reply->errorString()));
        return;
    }
    const QModbusDataUnit unit = reply->result();
    QByteArray payload;
    payload.resize(unit.valueCount() * 2);
    for (int i = 0; i < unit.valueCount(); ++i)
    {
        const quint16 v = unit.value(i);
        payload[2 * i]     = static_cast<char>((v >> 8) & 0xFF);
        payload[2 * i + 1] = static_cast<char>(v & 0xFF);
    }
    emit SigModbusReply(payload, GetEndpointInfo());
    emit SigDataReceived(payload, GetEndpointInfo());
}

bool ModbusWorker::ApplyConfig(const QVariantMap& config)
{
    m_mode = static_cast<Mode>(
        config.value(QStringLiteral("mode"), 0).toInt());

    m_tcpHost = config.value(QStringLiteral("tcpHost"),
                             QStringLiteral("127.0.0.1")).toString();
    m_tcpPort = static_cast<quint16>(
        config.value(QStringLiteral("tcpPort"), 502).toUInt());

    m_rtuPortName = config.value(QStringLiteral("rtuPortName")).toString();
    m_rtuBaudRate = config.value(QStringLiteral("rtuBaudRate"), 9600).toInt();
    m_rtuParity = config.value(QStringLiteral("rtuParity"), 0).toInt();
    m_rtuDataBits = config.value(QStringLiteral("rtuDataBits"), 8).toInt();
    m_rtuStopBits = config.value(QStringLiteral("rtuStopBits"), 1).toInt();

    m_serverAddress = config.value(QStringLiteral("serverAddress"), 1).toInt();
    m_responseTimeoutMs = config.value(QStringLiteral("responseTimeoutMs"),
                                       1000).toInt();
    m_numberOfRetries = config.value(QStringLiteral("numberOfRetries"),
                                     3).toInt();

    if (m_serverAddress < 1 || m_serverAddress > 247)
    {
        m_state = State::Error;
        emit SigErrorOccurred(
            QStringLiteral("从站地址无效：%1").arg(m_serverAddress));
        return false;
    }

    // 根据模式重建底层 device
    if (m_device != nullptr)
    {
        m_device->disconnectDevice();
        m_device->deleteLater();
        m_device = nullptr;
    }

    if (m_mode == Mode::Tcp)
    {
        if (m_tcpHost.isEmpty())
        {
            m_state = State::Error;
            emit SigErrorOccurred(QStringLiteral("Modbus TCP 主机为空"));
            return false;
        }
        auto* tcp = new QModbusTcpClient(this);
        m_device = tcp;
    }
    else
    {
        if (m_rtuPortName.isEmpty())
        {
            m_state = State::Error;
            emit SigErrorOccurred(QStringLiteral("Modbus RTU 串口名为空"));
            return false;
        }
        auto* rtu = new QModbusRtuSerialMaster(this);
        // QModbusRtuSerialClient 提供 setPortName/setBaudRate 等便捷方法，
        // 但 Qt 6 中统一通过 setConnectionParameter 设置串口参数以兼容全部派生类。
        rtu->setConnectionParameter(
            QModbusDevice::SerialPortNameParameter, m_rtuPortName);
        rtu->setConnectionParameter(
            QModbusDevice::SerialBaudRateParameter, m_rtuBaudRate);
        rtu->setConnectionParameter(
            QModbusDevice::SerialParityParameter,
            static_cast<QSerialPort::Parity>(m_rtuParity));
        rtu->setConnectionParameter(
            QModbusDevice::SerialDataBitsParameter,
            static_cast<QSerialPort::DataBits>(m_rtuDataBits));
        rtu->setConnectionParameter(
            QModbusDevice::SerialStopBitsParameter,
            static_cast<QSerialPort::StopBits>(m_rtuStopBits));
        m_device = rtu;
    }

    m_device->setTimeout(m_responseTimeoutMs);
    m_device->setNumberOfRetries(m_numberOfRetries);

    connect(m_device, &QModbusClient::stateChanged,
            this, &ModbusWorker::SlotStateChanged);
    connect(m_device, &QModbusClient::errorOccurred,
            this, &ModbusWorker::SlotErrorOccurred);

    if (m_mode == Mode::Tcp)
    {
        auto* tcp = qobject_cast<QModbusTcpClient*>(m_device);
        if (tcp != nullptr)
        {
            tcp->setConnectionParameter(QModbusDevice::NetworkAddressParameter,
                                       m_tcpHost);
            tcp->setConnectionParameter(QModbusDevice::NetworkPortParameter,
                                       m_tcpPort);
        }
    }
    return true;
}

void ModbusWorker::SendRequest(const QModbusDataUnit& unit, int functionCode)
{
    if (m_device == nullptr || m_state != State::Connected)
    {
        emit SigErrorOccurred(QStringLiteral("Modbus 未连接"));
        return;
    }
    // QModbusClient::sendRequest 是 protected 接口。
    // 公开 API 是 sendReadRequest / sendWriteRequest：依据 FunctionCode 选择。
    using FC = QModbusDataUnit::RegisterType;
    QModbusReply* reply = nullptr;
    switch (functionCode)
    {
        case FC::Coils:
        case FC::DiscreteInputs:
        case FC::InputRegisters:
        case FC::HoldingRegisters:
        {
            // 这两类单元都可读；写操作通过 setValue 已修改 unit.value()，
            // 需要根据 unit 是不是"待写"来区分。
            // 这里约定：调用方在 unit 内部已经填好 value 时视为"写"。
            const bool isWrite = (unit.valueCount() > 0);
            const bool isReadOnly = (functionCode == FC::DiscreteInputs
                                     || functionCode == FC::InputRegisters);
            if (isReadOnly || !isWrite)
            {
                reply = m_device->sendReadRequest(unit, m_serverAddress);
            }
            else
            {
                reply = m_device->sendWriteRequest(unit, m_serverAddress);
            }
            break;
        }
        default:
            reply = m_device->sendReadRequest(unit, m_serverAddress);
            break;
    }
    if (reply == nullptr)
    {
        emit SigErrorOccurred(
            QStringLiteral("Modbus 请求失败：%1").arg(m_device->errorString()));
        return;
    }
    if (reply->isFinished())
    {
        // 同步错误，立即清理
        reply->deleteLater();
        return;
    }
    connect(reply, &QModbusReply::finished,
            this, &ModbusWorker::SlotReplyReady);
}
