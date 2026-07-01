/**
* @file modbusworker.h
* @brief Modbus 协议实现（基于 QtSerialBus / Qt6）
*
* 面向调试助手的角色定位为 **Modbus Master**（主站 / 客户端）：
* - 支持 Modbus TCP（通过 QModbusTcpClient + QModbusDevice）
* - 支持 Modbus RTU over Serial（通过 QModbusRtuSerialMaster）
*
* 配置（QVariantMap 键）：
* - "mode"             int   0=TCP  1=RTU（默认 0）
* - "tcpHost"          QString   TCP server 地址（默认 127.0.0.1）
* - "tcpPort"          quint16   TCP server 端口（默认 502）
* - "rtuPortName"      QString   串口名（COMx、/dev/ttyUSB0）
* - "rtuBaudRate"      int       波特率（默认 9600）
* - "rtuParity"        int       0=None 1=Even 2=Odd 3=Space 4=Mark（默认 0）
* - "rtuDataBits"      int       5/6/7/8（默认 8）
* - "rtuStopBits"      int       1=One 2=Two（默认 1）
* - "serverAddress"    int       从站地址 / Unit ID（1..247，默认 1）
* - "responseTimeoutMs" int      响应超时（默认 1000ms）
* - "numberOfRetries"  int       重试次数（默认 3）
*
* 能力：
* - 通用发送：把要发送的字节视为"自定义 Modbus PDU"由 master 透传到 server（调试模式）
* - 读保持寄存器：ReadHoldingRegisters(addr, count)
* - 读输入寄存器：ReadInputRegisters(addr, count)
* - 读线圈：ReadCoils(addr, count)
* - 读离散量：ReadDiscreteInputs(addr, count)
* - 写单个保持寄存器：WriteSingleRegister(addr, value)
* - 写单个线圈：WriteSingleCoil(addr, on)
* - 写多个寄存器：WriteMultipleRegisters(addr, values)
* - 写多个线圈：WriteMultipleCoils(addr, values)
*
* 状态：Connecting（连接中）/ Connected（已连 server）/ Error
*
* 收到响应时 fromInfo = "modbus://<host>:<port>[/<unitId>]"
*/

#pragma once

#include "core/icommunication.h"

#include <QByteArray>
#include <QString>
#include <QVector>

class QModbusClient;
class QModbusReply;
class QModbusDataUnit;

class ModbusWorker : public ICommunication
{
    Q_OBJECT

public:
    /**
     * @brief 传输模式
     */
    enum class Mode
    {
        Tcp = 0,
        Rtu = 1,
    };

    explicit ModbusWorker(QObject* parent = nullptr);
    ~ModbusWorker() override;

    // ICommunication
    bool Open(const QVariantMap& config) override;
    void Close() override;
    bool SendData(const QByteArray& data) override;
    State GetState() const override;
    QString GetTypeName() const override;

    // Modbus 专属能力

    /**
     * @brief 当前是否已连 server
     */
    bool IsConnected() const;

    /**
     * @brief 端点信息 "tcp://host:port" 或 "rtu://port"
     */
    QString GetEndpointInfo() const;

    /**
     * @brief 读保持寄存器（function 0x03）
     */
    void ReadHoldingRegisters(int startAddr, int count);

    /**
     * @brief 读输入寄存器（function 0x04）
     */
    void ReadInputRegisters(int startAddr, int count);

    /**
     * @brief 读线圈（function 0x01）
     */
    void ReadCoils(int startAddr, int count);

    /**
     * @brief 读离散量输入（function 0x02）
     */
    void ReadDiscreteInputs(int startAddr, int count);

    /**
     * @brief 写单个寄存器（function 0x06）
     */
    void WriteSingleRegister(int addr, quint16 value);

    /**
     * @brief 写单个线圈（function 0x05）
     */
    void WriteSingleCoil(int addr, bool on);

    /**
     * @brief 写多个寄存器（function 0x10）
     */
    void WriteMultipleRegisters(int startAddr, const QVector<quint16>& values);

    /**
     * @brief 写多个线圈（function 0x0F）
     */
    void WriteMultipleCoils(int startAddr, const QVector<bool>& values);

signals:
    /**
     * @brief 通用 Modbus 响应（任意读/写结果都附带 raw PDU）
     * @param payload 服务器返回的字节
     * @param fromInfo 端点描述
     */
    void SigModbusReply(const QByteArray& payload, const QString& fromInfo);

private slots:
    void SlotStateChanged();
    void SlotErrorOccurred();
    void SlotReplyReady();

private:
    /**
     * @brief 应用配置并切换设备实现
     */
    bool ApplyConfig(const QVariantMap& config);

    /**
     * @brief 通用发送一个 Modbus 请求
     */
    void SendRequest(const QModbusDataUnit& unit, int functionCode);

    /** @brief 内部 Modbus client（owned，可能为 QModbusTcpClient 或 QModbusRtuSerialMaster） */
    QModbusClient* m_device = nullptr;

    /** @brief 当前状态 */
    State m_state = State::Disconnected;

    /** @brief 当前模式（TCP / RTU） */
    Mode m_mode = Mode::Tcp;

    /** @brief TCP 主机 / 端口 */
    QString m_tcpHost = QStringLiteral("127.0.0.1");
    quint16 m_tcpPort = 502;

    /** @brief RTU 串口参数 */
    QString m_rtuPortName;
    int m_rtuBaudRate = 9600;
    int m_rtuParity = 0;
    int m_rtuDataBits = 8;
    int m_rtuStopBits = 1;

    /** @brief 从站 / unit id */
    int m_serverAddress = 1;

    /** @brief 响应超时（毫秒） */
    int m_responseTimeoutMs = 1000;
    /** @brief 重试次数 */
    int m_numberOfRetries = 3;
};
