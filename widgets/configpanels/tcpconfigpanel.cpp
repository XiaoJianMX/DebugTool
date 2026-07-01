/**
 * @file tcpconfigpanel.cpp
 * @brief TcpConfigPanel 实现
 */

#include "tcpconfigpanel.h"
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

TcpConfigPanel::TcpConfigPanel(QWidget* parent)
    : IConfigPanel(parent)
{
    setObjectName(QStringLiteral("tcpConfigPanel"));
    // 高度跟随父布局（栈/分组）扩展，宽度按内容
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(ThemeDefines::Space2());

    // 注：本面板不再显示"模式"选择行。
    // Server/Client 角色由外部（MainWindow 的协议下拉）通过 SetRole 切换。
    // 内部 m_role 跟踪当前角色，GetConfig/SetConfig 按角色返回对应字段。

    // ---- Server 页 ----
    m_serverPage = new QWidget(this);
    auto* serverLayout = new QVBoxLayout(m_serverPage);
    serverLayout->setContentsMargins(0, ThemeDefines::Space2(), 0, 0);
    serverLayout->setSpacing(ThemeDefines::Space2());

    auto* serverAddrRow = new FormRow(m_serverPage);
    serverAddrRow->SetLabel(QStringLiteral("监听地址"));
    m_serverAddressEdit = UiFactory::CreateLineEdit(QStringLiteral("0.0.0.0 = 所有接口"), m_serverPage);
    serverAddrRow->SetField(m_serverAddressEdit);
    serverLayout->addWidget(serverAddrRow);

    auto* serverPortRow = new FormRow(m_serverPage);
    serverPortRow->SetLabel(QStringLiteral("监听端口"));
    m_serverPortSpin = UiFactory::CreateSpinBox(m_serverPage);
    m_serverPortSpin->setRange(1, 65535);
    m_serverPortSpin->setValue(8888);
    serverPortRow->SetField(m_serverPortSpin);
    serverLayout->addWidget(serverPortRow);

    auto* serverMaxRow = new FormRow(m_serverPage);
    serverMaxRow->SetLabel(QStringLiteral("最大连接数"));
    m_serverMaxConnSpin = UiFactory::CreateSpinBox(m_serverPage);
    m_serverMaxConnSpin->setRange(0, 10000);
    m_serverMaxConnSpin->setValue(0);
    m_serverMaxConnSpin->setSpecialValueText(QStringLiteral("不限"));
    serverMaxRow->SetField(m_serverMaxConnSpin);
    serverLayout->addWidget(serverMaxRow);
    serverLayout->addStretch();

    // ---- Client 页 ----
    m_clientPage = new QWidget(this);
    auto* clientLayout = new QVBoxLayout(m_clientPage);
    clientLayout->setContentsMargins(0, ThemeDefines::Space2(), 0, 0);
    clientLayout->setSpacing(ThemeDefines::Space2());

    auto* clientAddrRow = new FormRow(m_clientPage);
    clientAddrRow->SetLabel(QStringLiteral("远端地址"));
    m_clientAddressEdit = UiFactory::CreateLineEdit(QStringLiteral("127.0.0.1"), m_clientPage);
    clientAddrRow->SetField(m_clientAddressEdit);
    clientLayout->addWidget(clientAddrRow);

    auto* clientPortRow = new FormRow(m_clientPage);
    clientPortRow->SetLabel(QStringLiteral("远端端口"));
    m_clientPortSpin = UiFactory::CreateSpinBox(m_clientPage);
    m_clientPortSpin->setRange(1, 65535);
    m_clientPortSpin->setValue(8888);
    clientPortRow->SetField(m_clientPortSpin);
    clientLayout->addWidget(clientPortRow);

    m_clientAutoReconnectCheck = UiFactory::CreateCheckBox(QStringLiteral("启用自动重连"), m_clientPage);
    clientLayout->addWidget(m_clientAutoReconnectCheck);

    auto* clientIntervalRow = new FormRow(m_clientPage);
    clientIntervalRow->SetLabel(QStringLiteral("重连间隔"));
    m_clientReconnectSpin = UiFactory::CreateSpinBox(m_clientPage);
    m_clientReconnectSpin->setRange(100, 60000);
    m_clientReconnectSpin->setValue(3000);
    m_clientReconnectSpin->setSuffix(QStringLiteral(" ms"));
    clientIntervalRow->SetField(m_clientReconnectSpin);
    clientLayout->addWidget(clientIntervalRow);
    clientLayout->addStretch();

    // 栈
    m_roleStack = new QStackedWidget(this);
    m_roleStack->addWidget(m_serverPage);
    m_roleStack->addWidget(m_clientPage);
    root->addWidget(m_roleStack, 1);

    // 信号
    connect(m_serverAddressEdit, &QLineEdit::editingFinished,
            this, &TcpConfigPanel::SigConfigChanged);
    connect(m_serverPortSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &TcpConfigPanel::SigConfigChanged);
    connect(m_serverMaxConnSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &TcpConfigPanel::SigConfigChanged);
    connect(m_clientAddressEdit, &QLineEdit::editingFinished,
            this, &TcpConfigPanel::SigConfigChanged);
    connect(m_clientPortSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &TcpConfigPanel::SigConfigChanged);
    connect(m_clientAutoReconnectCheck, &QCheckBox::checkStateChanged,
            this, &TcpConfigPanel::SigConfigChanged);
    connect(m_clientReconnectSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &TcpConfigPanel::SigConfigChanged);

    SetRole(Role::Server);
}

/**
 * @brief 切换显示页
 */
void TcpConfigPanel::SetRole(Role role)
{
    m_role = role;
    const int idx = (role == Role::Server) ? 0 : 1;
    if (m_roleStack != nullptr)
    {
        m_roleStack->setCurrentIndex(idx);
    }
}

TcpConfigPanel::Role TcpConfigPanel::GetRole() const
{
    return m_role;
}

/**
 * @brief 取当前所有配置
 */
QVariantMap TcpConfigPanel::GetConfig() const
{
    QVariantMap config;
    if (m_role == Role::Server)
    {
        config.insert(QStringLiteral("address"), m_serverAddressEdit->text().trimmed().isEmpty()
                                                  ? QStringLiteral("0.0.0.0")
                                                  : m_serverAddressEdit->text().trimmed());
        config.insert(QStringLiteral("port"), m_serverPortSpin->value());
        config.insert(QStringLiteral("maxConnections"), m_serverMaxConnSpin->value());
    }
    else
    {
        config.insert(QStringLiteral("address"), m_clientAddressEdit->text().trimmed().isEmpty()
                                                  ? QStringLiteral("127.0.0.1")
                                                  : m_clientAddressEdit->text().trimmed());
        config.insert(QStringLiteral("port"), m_clientPortSpin->value());
        config.insert(QStringLiteral("autoReconnect"), m_clientAutoReconnectCheck->isChecked());
        config.insert(QStringLiteral("reconnectIntervalMs"), m_clientReconnectSpin->value());
    }
    return config;
}

/**
 * @brief 外部回填配置（按当前角色应用）
 */
void TcpConfigPanel::SetConfig(const QVariantMap& config)
{
    if (m_role == Role::Server)
    {
        if (config.contains(QStringLiteral("address")))
        {
            m_serverAddressEdit->setText(config.value(QStringLiteral("address")).toString());
        }
        if (config.contains(QStringLiteral("port")))
        {
            m_serverPortSpin->setValue(config.value(QStringLiteral("port")).toInt());
        }
        if (config.contains(QStringLiteral("maxConnections")))
        {
            m_serverMaxConnSpin->setValue(config.value(QStringLiteral("maxConnections")).toInt());
        }
    }
    else
    {
        if (config.contains(QStringLiteral("address")))
        {
            m_clientAddressEdit->setText(config.value(QStringLiteral("address")).toString());
        }
        if (config.contains(QStringLiteral("port")))
        {
            m_clientPortSpin->setValue(config.value(QStringLiteral("port")).toInt());
        }
        if (config.contains(QStringLiteral("autoReconnect")))
        {
            m_clientAutoReconnectCheck->setChecked(config.value(QStringLiteral("autoReconnect")).toBool());
        }
        if (config.contains(QStringLiteral("reconnectIntervalMs")))
        {
            m_clientReconnectSpin->setValue(config.value(QStringLiteral("reconnectIntervalMs")).toInt());
        }
    }
}


void TcpConfigPanel::SetComponentEnable(bool enable)
{
    // 递归锁定/解锁本面板内所有子控件：Server 页 + Client 页。
    // m_roleStack 内部子控件在两页中互斥可见，一起禁用/启用安全。
    SetChildrenEnabled(this, enable);
}
