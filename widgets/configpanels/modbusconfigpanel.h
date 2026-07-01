/**
* @file modbusconfigpanel.h
* @brief Modbus Master 配置面板
*
* 字段：
* - 传输模式：TCP / RTU
* - TCP：主机、端口
* - RTU：端口名、波特率、校验位、数据位、停止位
* - 通用：从站地址、超时、重试
*
* GetConfig 返回的 QVariantMap 键名与 ModbusWorker::Open 一致。
*/

#pragma once

#include "widgets/configpanels/iconfigpanel.h"

class QLineEdit;
class QSpinBox;
class QComboBox;
class QCheckBox;
class QGroupBox;
class QStackedWidget;

class ModbusConfigPanel : public IConfigPanel
{
    Q_OBJECT

public:
    explicit ModbusConfigPanel(QWidget* parent = nullptr);
    ~ModbusConfigPanel() override = default;

    // IConfigPanel
    QVariantMap GetConfig() const override;
    void        SetConfig(const QVariantMap& config) override;
    QString     GetProtocolName() const override { return QStringLiteral("Modbus"); }
    void SetComponentEnable(bool enable) override;

    /**
     * @brief 由 ModbusWorker 注入可用串口名（RTU 模式下刷新下拉）
     */
    void SetAvailablePorts(const QStringList& ports);

signals:
    // SigConfigChanged 由基类 IConfigPanel 提供

private:
    QComboBox* m_modeCombo = nullptr;     // 0=TCP 1=RTU
    QStackedWidget* m_transportStack = nullptr;
    QWidget* m_tcpPage = nullptr;
    QWidget* m_rtuPage = nullptr;

    // TCP
    QLineEdit* m_tcpHostEdit = nullptr;
    QSpinBox* m_tcpPortSpin = nullptr;

    // RTU
    QComboBox* m_rtuPortCombo = nullptr;
    QComboBox* m_rtuBaudCombo = nullptr;
    QComboBox* m_rtuDataBitsCombo = nullptr;
    QComboBox* m_rtuParityCombo = nullptr;
    QComboBox* m_rtuStopBitsCombo = nullptr;

    // 通用
    QSpinBox* m_unitIdSpin = nullptr;
    QSpinBox* m_timeoutSpin = nullptr;
    QSpinBox* m_retriesSpin = nullptr;
};
