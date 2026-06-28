/**
 * @file serialworker.h
 * @brief 串口协议实现
 *
 * 配置（QVariantMap 键）：
 * - "portName"        QString   串口名（COMx、/dev/ttyUSB0 等）
 * - "baudRate"        int       波特率（默认 9600）
 * - "dataBits"        int       数据位（5/6/7/8，默认 8）
 * - "parity"          int       0=None 1=Even 2=Odd 3=Space 4=Mark（默认 0）
 * - "stopBits"        int       1=One 2=Two（默认 1）
 * - "flowControl"     int       0=No 1=Hardware(RTS/CTS) 2=Software(XON/XOFF)（默认 0）
 * - "dtrOn"           bool      打开后是否拉高 DTR（默认 true）
 * - "rtsOn"           bool      打开后是否拉高 RTS（默认 true）
 *
 * 能力：
 * - 异步收发（DTR/RTS 立即生效）
 * - 端口热插拔信号（系统 add/remove 事件转发到 UI）
 * - 状态查询：IsOpen()、GetPortName()、GetSystemErrorString()
 */

#pragma once

#include "core/icommunication.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

class QSerialPort;

class SerialWorker : public ICommunication
{
    Q_OBJECT

public:
    explicit SerialWorker(QObject* parent = nullptr);
    ~SerialWorker() override;

    // ICommunication
    bool Open(const QVariantMap& config) override;
    void Close() override;
    bool SendData(const QByteArray& data) override;
    State GetState() const override;
    QString GetTypeName() const override;

    // 串口专属能力

    /**
     * @brief 系统可用串口列表（静态工具方法）
     */
    static QStringList GetAvailablePorts();

    /**
     * @brief 串口是否已打开
     */
    bool IsOpen() const;

    /**
     * @brief 当前串口名
     */
    QString GetPortName() const;

    /**
     * @brief 最近一次错误描述
     */
    QString GetSystemErrorString() const;

signals:
    /**
     * @brief 系统串口列表变化（热插拔事件）
     * @param ports 当前所有可用串口
     */
    void SigPortListChanged(const QStringList& ports);

private slots:
    void SlotReadyRead();
    void SlotError();

private:
    /**
     * @brief 解析配置并写入 QSerialPort
     */
    bool ApplyConfig(const QVariantMap& config);

    /**
     * @brief 链接系统 hotplug 信号（Qt 6.2+ QSerialPortInfo::availablePortChanged）
     */
    void WatchSystemPorts();

    /** @brief QSerialPort 实例（owned） */
    QSerialPort* m_serial = nullptr;
    /** @brief 当前状态 */
    State m_state = State::Disconnected;
    /** @brief 最近一次错误描述 */
    QString m_lastError;
};
