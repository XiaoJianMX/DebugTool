/**
* @file udpconfigpanel.cpp
* @brief UdpConfigPanel 实现
*/

#include "udpconfigpanel.h"
#include "widgets/components/formrow.h"
#include "widgets/components/uifactory.h"
#include "widgets/theme/themedefines.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>

UdpConfigPanel::UdpConfigPanel(QWidget* parent)
    : IConfigPanel(parent)
{
    setObjectName(QStringLiteral("udpConfigPanel"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(ThemeDefines::Space2());

    // ---- 本地绑定组 ----
    auto* localGroup = UiFactory::CreateGroupBox(QStringLiteral("本地绑定"), this);
    auto* localLayout = new QVBoxLayout(localGroup);
    localLayout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space3(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    localLayout->setSpacing(ThemeDefines::Space2());

    auto* localAddrRow = new FormRow(localGroup);
    localAddrRow->SetLabel(QStringLiteral("本地地址"));
    m_localAddressEdit = UiFactory::CreateLineEdit(
        QStringLiteral("0.0.0.0 = 所有接口"), localGroup);
    localAddrRow->SetField(m_localAddressEdit);
    localAddrRow->SetHint(QStringLiteral("默认 0.0.0.0 表示本机所有网络接口"));
    localLayout->addWidget(localAddrRow);

    auto* localPortRow = new FormRow(localGroup);
    localPortRow->SetLabel(QStringLiteral("本地端口"));
    m_localPortSpin = UiFactory::CreateSpinBox(localGroup);
    m_localPortSpin->setRange(0, 65535);
    m_localPortSpin->setValue(0);
    m_localPortSpin->setSpecialValueText(QStringLiteral("由系统分配"));
    localPortRow->SetField(m_localPortSpin);
    localLayout->addWidget(localPortRow);

    root->addWidget(localGroup);

    // ---- 默认远端组 ----
    auto* remoteGroup = UiFactory::CreateGroupBox(QStringLiteral("默认远端"), this);
    auto* remoteLayout = new QVBoxLayout(remoteGroup);
    remoteLayout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space3(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    remoteLayout->setSpacing(ThemeDefines::Space2());

    auto* remoteAddrRow = new FormRow(remoteGroup);
    remoteAddrRow->SetLabel(QStringLiteral("远端地址"));
    m_remoteAddressEdit = UiFactory::CreateLineEdit(
        QStringLiteral("目标 IP 或域名"), remoteGroup);
    m_remoteAddressEdit->setText(QStringLiteral("127.0.0.1"));
    remoteAddrRow->SetField(m_remoteAddressEdit);
    remoteLayout->addWidget(remoteAddrRow);

    auto* remotePortRow = new FormRow(remoteGroup);
    remotePortRow->SetLabel(QStringLiteral("远端端口"));
    m_remotePortSpin = UiFactory::CreateSpinBox(remoteGroup);
    m_remotePortSpin->setRange(1, 65535);
    m_remotePortSpin->setValue(9999);
    remotePortRow->SetField(m_remotePortSpin);
    remoteLayout->addWidget(remotePortRow);

    root->addWidget(remoteGroup);

    // ---- 高级选项组 ----
    auto* advGroup = UiFactory::CreateGroupBox(QStringLiteral("高级选项"), this);
    auto* advLayout = new QVBoxLayout(advGroup);
    advLayout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space3(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    advLayout->setSpacing(ThemeDefines::Space2());

    m_broadcastCheck = UiFactory::CreateCheckBox(
        QStringLiteral("启用广播 (255.255.255.255)"), advGroup);
    advLayout->addWidget(m_broadcastCheck);

    m_multicastCheck = UiFactory::CreateCheckBox(
        QStringLiteral("加入多播组"), advGroup);
    advLayout->addWidget(m_multicastCheck);

    auto* multiAddrRow = new FormRow(advGroup);
    multiAddrRow->SetLabel(QStringLiteral("多播地址"));
    m_multicastAddressEdit = UiFactory::CreateLineEdit(
        QStringLiteral("如 224.0.0.1"), advGroup);
    multiAddrRow->SetField(m_multicastAddressEdit);
    multiAddrRow->SetHint(
        QStringLiteral("多播地址范围 224.0.0.0 ~ 239.255.255.255"));
    advLayout->addWidget(multiAddrRow);

    auto* ttlRow = new FormRow(advGroup);
    ttlRow->SetLabel(QStringLiteral("TTL"));
    m_ttlSpin = UiFactory::CreateSpinBox(advGroup);
    m_ttlSpin->setRange(1, 255);
    m_ttlSpin->setValue(64);
    ttlRow->SetField(m_ttlSpin);
    advLayout->addWidget(ttlRow);

    root->addWidget(advGroup);

    // ---- 提示 ----
    m_hintLabel = UiFactory::CreateLabel(
        QStringLiteral("提示：UDP 无连接；本地端口绑定后即可收发数据报"),
        this, QStringLiteral("muted"));
    root->addWidget(m_hintLabel);

    root->addStretch();

    // ---- 信号 ----
    auto connectLineEdit = [this](QLineEdit* e) {
        connect(e, &QLineEdit::editingFinished,
                this, &UdpConfigPanel::SigConfigChanged);
    };
    auto connectSpin = [this](QSpinBox* s) {
        connect(s, qOverload<int>(&QSpinBox::valueChanged),
                this, &UdpConfigPanel::SigConfigChanged);
    };

    connectLineEdit(m_localAddressEdit);
    connectSpin(m_localPortSpin);
    connectLineEdit(m_remoteAddressEdit);
    connectSpin(m_remotePortSpin);
    connect(m_broadcastCheck, &QCheckBox::toggled,
            this, &UdpConfigPanel::SigConfigChanged);
    connect(m_multicastCheck, &QCheckBox::toggled,
            this, [this](bool on) {
                m_multicastAddressEdit->setEnabled(on);
                emit SigConfigChanged();
            });
    connectLineEdit(m_multicastAddressEdit);
    connectSpin(m_ttlSpin);

    // 初始时多播地址框在多播未启用时禁用
    m_multicastAddressEdit->setEnabled(false);
}

/**
 * @brief 取当前配置
 */
QVariantMap UdpConfigPanel::GetConfig() const
{
    QVariantMap cfg;
    cfg.insert(QStringLiteral("localAddress"),
               m_localAddressEdit->text().trimmed().isEmpty()
                   ? QStringLiteral("0.0.0.0")
                   : m_localAddressEdit->text().trimmed());
    cfg.insert(QStringLiteral("localPort"), m_localPortSpin->value());
    cfg.insert(QStringLiteral("remoteAddress"),
               m_remoteAddressEdit->text().trimmed().isEmpty()
                   ? QStringLiteral("127.0.0.1")
                   : m_remoteAddressEdit->text().trimmed());
    cfg.insert(QStringLiteral("remotePort"), m_remotePortSpin->value());
    cfg.insert(QStringLiteral("enableBroadcast"), m_broadcastCheck->isChecked());
    cfg.insert(QStringLiteral("joinMulticast"), m_multicastCheck->isChecked());
    if (m_multicastCheck->isChecked())
    {
        cfg.insert(QStringLiteral("multicastAddress"),
                   m_multicastAddressEdit->text().trimmed());
    }
    else
    {
        cfg.insert(QStringLiteral("multicastAddress"), QString());
    }
    cfg.insert(QStringLiteral("ttl"), m_ttlSpin->value());
    return cfg;
}

/**
 * @brief 回填配置
 */
void UdpConfigPanel::SetConfig(const QVariantMap& config)
{
    if (config.contains(QStringLiteral("localAddress")))
    {
        m_localAddressEdit->setText(
            config.value(QStringLiteral("localAddress")).toString());
    }
    if (config.contains(QStringLiteral("localPort")))
    {
        m_localPortSpin->setValue(
            config.value(QStringLiteral("localPort")).toInt());
    }
    if (config.contains(QStringLiteral("remoteAddress")))
    {
        m_remoteAddressEdit->setText(
            config.value(QStringLiteral("remoteAddress")).toString());
    }
    if (config.contains(QStringLiteral("remotePort")))
    {
        m_remotePortSpin->setValue(
            config.value(QStringLiteral("remotePort")).toInt());
    }
    if (config.contains(QStringLiteral("enableBroadcast")))
    {
        m_broadcastCheck->setChecked(
            config.value(QStringLiteral("enableBroadcast")).toBool());
    }
    if (config.contains(QStringLiteral("joinMulticast")))
    {
        const bool on = config.value(QStringLiteral("joinMulticast")).toBool();
        m_multicastCheck->setChecked(on);
        m_multicastAddressEdit->setEnabled(on);
    }
    if (config.contains(QStringLiteral("multicastAddress")))
    {
        m_multicastAddressEdit->setText(
            config.value(QStringLiteral("multicastAddress")).toString());
    }
    if (config.contains(QStringLiteral("ttl")))
    {
        m_ttlSpin->setValue(config.value(QStringLiteral("ttl")).toInt());
    }
}


void UdpConfigPanel::SetComponentEnable(bool enable)
{
    // 递归锁定/解锁本面板内所有子控件：
    //   本地绑定地址/端口、远端地址/端口、广播/多播/TTL、高级选项。
    SetChildrenEnabled(this, enable);
}