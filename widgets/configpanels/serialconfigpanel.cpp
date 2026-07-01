/**
 * @file serialconfigpanel.cpp
 * @brief SerialConfigPanel 实现
 */

#include "serialconfigpanel.h"
#include "protocols/serialworker.h"
#include "widgets/components/formrow.h"
#include "widgets/components/uifactory.h"
#include "widgets/theme/themedefines.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QSpinBox>
#include <QVBoxLayout>

SerialConfigPanel::SerialConfigPanel(QWidget* parent)
    : IConfigPanel(parent)
{
    setObjectName(QStringLiteral("serialConfigPanel"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(ThemeDefines::Space2());

    // ---- 端口名（带刷新按钮） ----
    auto* portRow = new QHBoxLayout;
    portRow->addWidget(UiFactory::CreateLabel(QStringLiteral("端口："), this));
    m_portCombo = UiFactory::CreateComboBox(this);
    m_portCombo->setEditable(true);
    portRow->addWidget(m_portCombo, 1);
    m_refreshBtn = UiFactory::CreateButton(QStringLiteral("刷新"), this,
                                            UiFactory::ButtonVariant::Ghost,
                                            ThemeDefines::Size::Sm);
    portRow->addWidget(m_refreshBtn);
    root->addLayout(portRow);

    m_statusLabel = UiFactory::CreateLabel(QStringLiteral("提示：按 刷新 枚举系统串口"), this,
                                           QStringLiteral("caption"));
    root->addWidget(m_statusLabel);

    // ---- 波特率 ----
    auto* baudRow = new FormRow(this);
    baudRow->SetLabel(QStringLiteral("波特率"));
    m_baudCombo = UiFactory::CreateComboBox(this);
    m_baudCombo->setEditable(true);
    m_baudCombo->addItems({
        QStringLiteral("1200"), QStringLiteral("2400"), QStringLiteral("4800"),
        QStringLiteral("9600"), QStringLiteral("14400"), QStringLiteral("19200"),
        QStringLiteral("38400"), QStringLiteral("57600"), QStringLiteral("115200"),
        QStringLiteral("230400"), QStringLiteral("460800"), QStringLiteral("921600")
    });
    m_baudCombo->setCurrentText(QStringLiteral("9600"));
    baudRow->SetField(m_baudCombo);
    root->addWidget(baudRow);

    // ---- 数据位 ----
    auto* dataRow = new FormRow(this);
    dataRow->SetLabel(QStringLiteral("数据位"));
    m_dataBitsCombo = UiFactory::CreateComboBox(this);
    m_dataBitsCombo->addItems({ QStringLiteral("5"), QStringLiteral("6"),
                                QStringLiteral("7"), QStringLiteral("8") });
    m_dataBitsCombo->setCurrentText(QStringLiteral("8"));
    dataRow->SetField(m_dataBitsCombo);
    root->addWidget(dataRow);

    // ---- 校验位 ----
    auto* parityRow = new FormRow(this);
    parityRow->SetLabel(QStringLiteral("校验位"));
    m_parityCombo = UiFactory::CreateComboBox(this);
    m_parityCombo->addItems({
        QStringLiteral("None"), QStringLiteral("Even"),
        QStringLiteral("Odd"),  QStringLiteral("Space"), QStringLiteral("Mark")
    });
    m_parityCombo->setCurrentIndex(0);
    parityRow->SetField(m_parityCombo);
    root->addWidget(parityRow);

    // ---- 停止位 ----
    auto* stopRow = new FormRow(this);
    stopRow->SetLabel(QStringLiteral("停止位"));
    m_stopBitsCombo = UiFactory::CreateComboBox(this);
    m_stopBitsCombo->addItems({ QStringLiteral("1"), QStringLiteral("2") });
    m_stopBitsCombo->setCurrentIndex(0);
    stopRow->SetField(m_stopBitsCombo);
    root->addWidget(stopRow);

    // ---- 流控 ----
    auto* flowRow = new FormRow(this);
    flowRow->SetLabel(QStringLiteral("流控"));
    m_flowCombo = UiFactory::CreateComboBox(this);
    m_flowCombo->addItems({
        QStringLiteral("None"),
        QStringLiteral("Hardware (RTS/CTS)"),
        QStringLiteral("Software (XON/XOFF)")
    });
    m_flowCombo->setCurrentIndex(0);
    flowRow->SetField(m_flowCombo);
    root->addWidget(flowRow);

    // ---- DTR / RTS ----
    auto* dtrRtsRow = new QHBoxLayout;
    m_dtrCheck = UiFactory::CreateCheckBox(QStringLiteral("启用 DTR"), this);
    m_dtrCheck->setChecked(false);
    m_rtsCheck = UiFactory::CreateCheckBox(QStringLiteral("启用 RTS"), this);
    m_rtsCheck->setChecked(false);
    dtrRtsRow->addWidget(m_dtrCheck);
    dtrRtsRow->addWidget(m_rtsCheck);
    dtrRtsRow->addStretch();
    root->addLayout(dtrRtsRow);

    root->addStretch();

    // ---- 信号 ----
    connect(m_refreshBtn, &QPushButton::clicked, this, [this]() {
        emit SigRefreshRequested();
        RefreshPorts();
    });
    connect(m_portCombo, &QComboBox::currentTextChanged,
            this, &SerialConfigPanel::SigConfigChanged);
    connect(m_baudCombo, &QComboBox::currentTextChanged,
            this, &SerialConfigPanel::SigConfigChanged);
    connect(m_dataBitsCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &SerialConfigPanel::SigConfigChanged);
    connect(m_parityCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &SerialConfigPanel::SigConfigChanged);
    connect(m_stopBitsCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &SerialConfigPanel::SigConfigChanged);
    connect(m_flowCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &SerialConfigPanel::SigConfigChanged);
    connect(m_dtrCheck, &QCheckBox::toggled, this, &SerialConfigPanel::SigConfigChanged);
    connect(m_rtsCheck, &QCheckBox::toggled, this, &SerialConfigPanel::SigConfigChanged);
}

/**
 * @brief 取当前配置
 */
QVariantMap SerialConfigPanel::GetConfig() const
{
    QVariantMap cfg;
    cfg.insert(QStringLiteral("portName"), m_portCombo->currentText().trimmed());
    cfg.insert(QStringLiteral("baudRate"), m_baudCombo->currentText().toInt());
    cfg.insert(QStringLiteral("dataBits"), m_dataBitsCombo->currentText().toInt());
    cfg.insert(QStringLiteral("parity"), m_parityCombo->currentIndex());
    cfg.insert(QStringLiteral("stopBits"), m_stopBitsCombo->currentIndex() + 1);
    cfg.insert(QStringLiteral("flowControl"), m_flowCombo->currentIndex());
    cfg.insert(QStringLiteral("dtrOn"), m_dtrCheck->isChecked());
    cfg.insert(QStringLiteral("rtsOn"), m_rtsCheck->isChecked());
    return cfg;
}

/**
 * @brief 回填配置
 */
void SerialConfigPanel::SetConfig(const QVariantMap& config)
{
    if (config.contains(QStringLiteral("portName")))
    {
        m_portCombo->setCurrentText(config.value(QStringLiteral("portName")).toString());
    }
    if (config.contains(QStringLiteral("baudRate")))
    {
        m_baudCombo->setCurrentText(QString::number(config.value(QStringLiteral("baudRate")).toInt()));
    }
    if (config.contains(QStringLiteral("dataBits")))
    {
        m_dataBitsCombo->setCurrentText(QString::number(config.value(QStringLiteral("dataBits")).toInt()));
    }
    if (config.contains(QStringLiteral("parity")))
    {
        m_parityCombo->setCurrentIndex(config.value(QStringLiteral("parity")).toInt());
    }
    if (config.contains(QStringLiteral("stopBits")))
    {
        m_stopBitsCombo->setCurrentIndex(config.value(QStringLiteral("stopBits")).toInt() - 1);
    }
    if (config.contains(QStringLiteral("flowControl")))
    {
        m_flowCombo->setCurrentIndex(config.value(QStringLiteral("flowControl")).toInt());
    }
    if (config.contains(QStringLiteral("dtrOn")))
    {
        m_dtrCheck->setChecked(config.value(QStringLiteral("dtrOn")).toBool());
    }
    if (config.contains(QStringLiteral("rtsOn")))
    {
        m_rtsCheck->setChecked(config.value(QStringLiteral("rtsOn")).toBool());
    }
}

/**
 * @brief 刷新端口列表（主动调用 QSerialPortInfo）
 */
void SerialConfigPanel::RefreshPorts()
{
    SetAvailablePorts(SerialWorker::GetAvailablePorts());
}

void SerialConfigPanel::SetAvailablePorts(const QStringList& ports)
{
    const QString current = m_portCombo->currentText();
    m_portCombo->clear();
    if (ports.isEmpty())
    {
        m_portCombo->addItem(QString());
        m_statusLabel->setText(QStringLiteral("未发现系统串口，可手动输入"));
    }
    else
    {
        m_portCombo->addItems(ports);
        m_statusLabel->setText(QStringLiteral("可用：%1 个").arg(ports.size()));
    }
    // 恢复用户原输入（如果在列表中就选中）
    if (!current.isEmpty())
    {
        const int idx = m_portCombo->findText(current);
        if (idx >= 0)
        {
            m_portCombo->setCurrentIndex(idx);
        }
        else
        {
            m_portCombo->setCurrentText(current);
        }
    }
}

void SerialConfigPanel::SetComponentEnable(bool enable)
{
    // 递归锁定/解锁本面板内所有子控件：
    //   端口下拉/刷新按钮、波特率/数据位/校验位/停止位/流控、DTR/RTS。
    SetChildrenEnabled(this, enable);
}

// （collectAvailablePortsStatic 已删除：直接调用 SerialWorker::GetAvailablePorts）
