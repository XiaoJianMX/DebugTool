/**
* @file modbusconfigpanel.cpp
* @brief ModbusConfigPanel 实现
*/

#include "modbusconfigpanel.h"
#include "widgets/components/formrow.h"
#include "widgets/components/uifactory.h"
#include "widgets/theme/themedefines.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

ModbusConfigPanel::ModbusConfigPanel(QWidget* parent)
    : IConfigPanel(parent)
{
    setObjectName(QStringLiteral("modbusConfigPanel"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(ThemeDefines::Space2());

    // ---- 传输模式 ----
    auto* modeGroup = UiFactory::CreateGroupBox(
        QStringLiteral("传输模式"), this);
    auto* modeLayout = new QVBoxLayout(modeGroup);
    modeLayout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space3(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    modeLayout->setSpacing(ThemeDefines::Space1());

    auto* modeRow = new FormRow(modeGroup);
    modeRow->SetLabel(QStringLiteral("模式"));
    m_modeCombo = UiFactory::CreateComboBox(modeGroup);
    m_modeCombo->addItems({ QStringLiteral("Modbus TCP"),
                            QStringLiteral("Modbus RTU") });
    m_modeCombo->setCurrentIndex(0);
    modeRow->SetField(m_modeCombo);
    modeLayout->addWidget(modeRow);
    root->addWidget(modeGroup);

    // ---- 传输参数（栈切换） ----
    m_transportStack = new QStackedWidget(this);

    // ---- TCP 页 ----
    m_tcpPage = new QWidget(this);
    auto* tcpLayout = new QVBoxLayout(m_tcpPage);
    tcpLayout->setContentsMargins(0, 0, 0, 0);
    tcpLayout->setSpacing(ThemeDefines::Space1());

    auto* tcpHostRow = new FormRow(m_tcpPage);
    tcpHostRow->SetLabel(QStringLiteral("主机"));
    m_tcpHostEdit = UiFactory::CreateLineEdit(
        QStringLiteral("Modbus server IP / 域名"), m_tcpPage);
    m_tcpHostEdit->setText(QStringLiteral("127.0.0.1"));
    tcpHostRow->SetField(m_tcpHostEdit);
    tcpLayout->addWidget(tcpHostRow);

    auto* tcpPortRow = new FormRow(m_tcpPage);
    tcpPortRow->SetLabel(QStringLiteral("端口"));
    m_tcpPortSpin = UiFactory::CreateSpinBox(m_tcpPage);
    m_tcpPortSpin->setRange(1, 65535);
    m_tcpPortSpin->setValue(502);
    tcpPortRow->SetField(m_tcpPortSpin);
    tcpLayout->addWidget(tcpPortRow);
    tcpLayout->addStretch();

    m_transportStack->addWidget(m_tcpPage);

    // ---- RTU 页 ----
    m_rtuPage = new QWidget(this);
    auto* rtuLayout = new QVBoxLayout(m_rtuPage);
    rtuLayout->setContentsMargins(0, 0, 0, 0);
    rtuLayout->setSpacing(ThemeDefines::Space1());

    auto* portRow = new FormRow(m_rtuPage);
    portRow->SetLabel(QStringLiteral("串口"));
    m_rtuPortCombo = UiFactory::CreateComboBox(m_rtuPage);
    m_rtuPortCombo->setEditable(true);
    portRow->SetField(m_rtuPortCombo);
    rtuLayout->addWidget(portRow);

    auto* baudRow = new FormRow(m_rtuPage);
    baudRow->SetLabel(QStringLiteral("波特率"));
    m_rtuBaudCombo = UiFactory::CreateComboBox(m_rtuPage);
    m_rtuBaudCombo->setEditable(true);
    m_rtuBaudCombo->addItems({
        QStringLiteral("1200"), QStringLiteral("2400"),
        QStringLiteral("4800"), QStringLiteral("9600"),
        QStringLiteral("19200"), QStringLiteral("38400"),
        QStringLiteral("57600"), QStringLiteral("115200") });
    m_rtuBaudCombo->setCurrentText(QStringLiteral("9600"));
    baudRow->SetField(m_rtuBaudCombo);
    rtuLayout->addWidget(baudRow);

    auto* dataRow = new FormRow(m_rtuPage);
    dataRow->SetLabel(QStringLiteral("数据位"));
    m_rtuDataBitsCombo = UiFactory::CreateComboBox(m_rtuPage);
    m_rtuDataBitsCombo->addItems(
        { QStringLiteral("5"), QStringLiteral("6"),
          QStringLiteral("7"), QStringLiteral("8") });
    m_rtuDataBitsCombo->setCurrentText(QStringLiteral("8"));
    dataRow->SetField(m_rtuDataBitsCombo);
    rtuLayout->addWidget(dataRow);

    auto* parityRow = new FormRow(m_rtuPage);
    parityRow->SetLabel(QStringLiteral("校验位"));
    m_rtuParityCombo = UiFactory::CreateComboBox(m_rtuPage);
    m_rtuParityCombo->addItems(
        { QStringLiteral("None"), QStringLiteral("Even"),
          QStringLiteral("Odd"),  QStringLiteral("Space"),
          QStringLiteral("Mark") });
    m_rtuParityCombo->setCurrentIndex(0);
    parityRow->SetField(m_rtuParityCombo);
    rtuLayout->addWidget(parityRow);

    auto* stopRow = new FormRow(m_rtuPage);
    stopRow->SetLabel(QStringLiteral("停止位"));
    m_rtuStopBitsCombo = UiFactory::CreateComboBox(m_rtuPage);
    m_rtuStopBitsCombo->addItems(
        { QStringLiteral("1"), QStringLiteral("2") });
    m_rtuStopBitsCombo->setCurrentIndex(0);
    stopRow->SetField(m_rtuStopBitsCombo);
    rtuLayout->addWidget(stopRow);

    rtuLayout->addStretch();

    m_transportStack->addWidget(m_rtuPage);
    root->addWidget(m_transportStack);

    // ---- 通用参数 ----
    auto* commonGroup = UiFactory::CreateGroupBox(
        QStringLiteral("通用参数"), this);
    auto* commonLayout = new QVBoxLayout(commonGroup);
    commonLayout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space3(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    commonLayout->setSpacing(ThemeDefines::Space1());

    auto* unitRow = new FormRow(commonGroup);
    unitRow->SetLabel(QStringLiteral("从站地址"));
    m_unitIdSpin = UiFactory::CreateSpinBox(commonGroup);
    m_unitIdSpin->setRange(1, 247);
    m_unitIdSpin->setValue(1);
    unitRow->SetField(m_unitIdSpin);
    commonLayout->addWidget(unitRow);

    auto* timeoutRow = new FormRow(commonGroup);
    timeoutRow->SetLabel(QStringLiteral("响应超时"));
    m_timeoutSpin = UiFactory::CreateSpinBox(commonGroup);
    m_timeoutSpin->setRange(50, 60000);
    m_timeoutSpin->setValue(1000);
    m_timeoutSpin->setSuffix(QStringLiteral(" ms"));
    timeoutRow->SetField(m_timeoutSpin);
    commonLayout->addWidget(timeoutRow);

    auto* retryRow = new FormRow(commonGroup);
    retryRow->SetLabel(QStringLiteral("重试次数"));
    m_retriesSpin = UiFactory::CreateSpinBox(commonGroup);
    m_retriesSpin->setRange(0, 10);
    m_retriesSpin->setValue(3);
    retryRow->SetField(m_retriesSpin);
    commonLayout->addWidget(retryRow);

    root->addWidget(commonGroup);
    root->addStretch();

    // ---- 信号 ----
    connect(m_modeCombo,
            qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int idx) {
                m_transportStack->setCurrentIndex(idx);
                emit SigConfigChanged();
            });

    auto connectLine = [this](QLineEdit* e) {
        connect(e, &QLineEdit::editingFinished,
                this, &ModbusConfigPanel::SigConfigChanged);
    };
    auto connectSpin = [this](QSpinBox* s) {
        connect(s, qOverload<int>(&QSpinBox::valueChanged),
                this, &ModbusConfigPanel::SigConfigChanged);
    };
    auto connectCombo = [this](QComboBox* c) {
        connect(c, qOverload<int>(&QComboBox::currentIndexChanged),
                this, &ModbusConfigPanel::SigConfigChanged);
    };

    connectLine(m_tcpHostEdit);
    connectSpin(m_tcpPortSpin);
    connectCombo(m_rtuPortCombo);
    connectCombo(m_rtuBaudCombo);
    connectCombo(m_rtuDataBitsCombo);
    connectCombo(m_rtuParityCombo);
    connectCombo(m_rtuStopBitsCombo);
    connectSpin(m_unitIdSpin);
    connectSpin(m_timeoutSpin);
    connectSpin(m_retriesSpin);
}

/**
 * @brief 取当前配置
 */
QVariantMap ModbusConfigPanel::GetConfig() const
{
    QVariantMap cfg;
    cfg.insert(QStringLiteral("mode"), m_modeCombo->currentIndex());
    cfg.insert(QStringLiteral("tcpHost"), m_tcpHostEdit->text().trimmed());
    cfg.insert(QStringLiteral("tcpPort"), m_tcpPortSpin->value());

    cfg.insert(QStringLiteral("rtuPortName"),
               m_rtuPortCombo->currentText().trimmed());
    cfg.insert(QStringLiteral("rtuBaudRate"),
               m_rtuBaudCombo->currentText().toInt());
    cfg.insert(QStringLiteral("rtuDataBits"),
               m_rtuDataBitsCombo->currentText().toInt());
    cfg.insert(QStringLiteral("rtuParity"),
               m_rtuParityCombo->currentIndex());
    cfg.insert(QStringLiteral("rtuStopBits"),
               m_rtuStopBitsCombo->currentIndex() + 1);

    cfg.insert(QStringLiteral("serverAddress"), m_unitIdSpin->value());
    cfg.insert(QStringLiteral("responseTimeoutMs"), m_timeoutSpin->value());
    cfg.insert(QStringLiteral("numberOfRetries"), m_retriesSpin->value());
    return cfg;
}

/**
 * @brief 回填配置
 */
void ModbusConfigPanel::SetConfig(const QVariantMap& config)
{
    if (config.contains(QStringLiteral("mode")))
    {
        const int idx = config.value(QStringLiteral("mode")).toInt();
        m_modeCombo->setCurrentIndex(idx);
        m_transportStack->setCurrentIndex(idx);
    }
    if (config.contains(QStringLiteral("tcpHost")))
    {
        m_tcpHostEdit->setText(
            config.value(QStringLiteral("tcpHost")).toString());
    }
    if (config.contains(QStringLiteral("tcpPort")))
    {
        m_tcpPortSpin->setValue(
            config.value(QStringLiteral("tcpPort")).toInt());
    }
    if (config.contains(QStringLiteral("rtuPortName")))
    {
        m_rtuPortCombo->setCurrentText(
            config.value(QStringLiteral("rtuPortName")).toString());
    }
    if (config.contains(QStringLiteral("rtuBaudRate")))
    {
        m_rtuBaudCombo->setCurrentText(QString::number(
            config.value(QStringLiteral("rtuBaudRate")).toInt()));
    }
    if (config.contains(QStringLiteral("rtuDataBits")))
    {
        m_rtuDataBitsCombo->setCurrentText(QString::number(
            config.value(QStringLiteral("rtuDataBits")).toInt()));
    }
    if (config.contains(QStringLiteral("rtuParity")))
    {
        m_rtuParityCombo->setCurrentIndex(
            config.value(QStringLiteral("rtuParity")).toInt());
    }
    if (config.contains(QStringLiteral("rtuStopBits")))
    {
        m_rtuStopBitsCombo->setCurrentIndex(
            config.value(QStringLiteral("rtuStopBits")).toInt() - 1);
    }
    if (config.contains(QStringLiteral("serverAddress")))
    {
        m_unitIdSpin->setValue(
            config.value(QStringLiteral("serverAddress")).toInt());
    }
    if (config.contains(QStringLiteral("responseTimeoutMs")))
    {
        m_timeoutSpin->setValue(
            config.value(QStringLiteral("responseTimeoutMs")).toInt());
    }
    if (config.contains(QStringLiteral("numberOfRetries")))
    {
        m_retriesSpin->setValue(
            config.value(QStringLiteral("numberOfRetries")).toInt());
    }
}

/**
 * @brief 由外部注入可用串口（热插拔或刷新时调用）
 */
void ModbusConfigPanel::SetAvailablePorts(const QStringList& ports)
{
    const QString current = m_rtuPortCombo->currentText();
    m_rtuPortCombo->clear();
    if (ports.isEmpty())
    {
        m_rtuPortCombo->addItem(QString());
    }
    else
    {
        m_rtuPortCombo->addItems(ports);
    }
    if (!current.isEmpty())
    {
        const int idx = m_rtuPortCombo->findText(current);
        if (idx >= 0) m_rtuPortCombo->setCurrentIndex(idx);
        else m_rtuPortCombo->setCurrentText(current);
    }
}


void ModbusConfigPanel::SetComponentEnable(bool enable)
{
    // 递归锁定/解锁本面板内所有子控件：
    //   传输模式(TCP/RTU)、TCP/RTU 子页所有字段、从站/超时/重试。
    SetChildrenEnabled(this, enable);
}