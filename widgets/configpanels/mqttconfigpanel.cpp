/**
* @file mqttconfigpanel.cpp
* @brief MqttConfigPanel 实现
*/

#include "mqttconfigpanel.h"
#include "widgets/components/formrow.h"
#include "widgets/components/uifactory.h"
#include "widgets/theme/themedefines.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

MqttConfigPanel::MqttConfigPanel(QWidget* parent)
    : IConfigPanel(parent)
{
    setObjectName(QStringLiteral("mqttConfigPanel"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(ThemeDefines::Space2());

    // ---- Broker 连接 ----
    auto* connGroup = UiFactory::CreateGroupBox(QStringLiteral("Broker 连接"), this);
    auto* connLayout = new QVBoxLayout(connGroup);
    connLayout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space3(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    connLayout->setSpacing(ThemeDefines::Space2());

    auto* hostRow = new FormRow(connGroup);
    hostRow->SetLabel(QStringLiteral("Broker 地址"));
    m_hostEdit = UiFactory::CreateLineEdit(QStringLiteral("127.0.0.1 或 mqtt.example.com"), connGroup);
    m_hostEdit->setText(QStringLiteral("127.0.0.1"));
    hostRow->SetField(m_hostEdit);
    connLayout->addWidget(hostRow);

    auto* portRow = new FormRow(connGroup);
    portRow->SetLabel(QStringLiteral("端口"));
    m_portSpin = UiFactory::CreateSpinBox(connGroup);
    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(1883);
    portRow->SetField(m_portSpin);
    connLayout->addWidget(portRow);

    auto* clientIdRow = new FormRow(connGroup);
    clientIdRow->SetLabel(QStringLiteral("客户端 ID"));
    m_clientIdEdit = UiFactory::CreateLineEdit(
        QStringLiteral("留空将自动生成"), connGroup);
    clientIdRow->SetField(m_clientIdEdit);
    connLayout->addWidget(clientIdRow);

    auto* userRow = new FormRow(connGroup);
    userRow->SetLabel(QStringLiteral("用户名"));
    m_usernameEdit = UiFactory::CreateLineEdit(
        QStringLiteral("可选"), connGroup);
    userRow->SetField(m_usernameEdit);
    connLayout->addWidget(userRow);

    auto* passRow = new FormRow(connGroup);
    passRow->SetLabel(QStringLiteral("密码"));
    m_passwordEdit = UiFactory::CreateLineEdit(
        QStringLiteral("可选"), connGroup);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    passRow->SetField(m_passwordEdit);
    connLayout->addWidget(passRow);

    root->addWidget(connGroup);

    // ---- 高级 ----
    auto* advGroup = UiFactory::CreateGroupBox(QStringLiteral("高级"), this);
    auto* advLayout = new QVBoxLayout(advGroup);
    advLayout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space3(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    advLayout->setSpacing(ThemeDefines::Space2());

    auto* keepRow = new FormRow(advGroup);
    keepRow->SetLabel(QStringLiteral("心跳间隔"));
    m_keepAliveSpin = UiFactory::CreateSpinBox(advGroup);
    m_keepAliveSpin->setRange(5, 3600);
    m_keepAliveSpin->setValue(60);
    m_keepAliveSpin->setSuffix(QStringLiteral(" s"));
    keepRow->SetField(m_keepAliveSpin);
    advLayout->addWidget(keepRow);

    m_cleanSessionCheck = UiFactory::CreateCheckBox(
        QStringLiteral("Clean Session（干净会话）"), advGroup);
    m_cleanSessionCheck->setChecked(true);
    advLayout->addWidget(m_cleanSessionCheck);

    m_autoReconnectCheck = UiFactory::CreateCheckBox(
        QStringLiteral("启用自动重连"), advGroup);
    m_autoReconnectCheck->setChecked(true);
    advLayout->addWidget(m_autoReconnectCheck);

    m_useSslCheck = UiFactory::CreateCheckBox(
        QStringLiteral("启用 SSL/TLS（端口 8883）"), advGroup);
    advLayout->addWidget(m_useSslCheck);

    root->addWidget(advGroup);

    // ---- 遗嘱 ----
    auto* willGroup = UiFactory::CreateGroupBox(
        QStringLiteral("遗嘱 (Last Will)"), this);
    auto* willLayout = new QVBoxLayout(willGroup);
    willLayout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space3(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    willLayout->setSpacing(ThemeDefines::Space2());

    auto* willTopicRow = new FormRow(willGroup);
    willTopicRow->SetLabel(QStringLiteral("遗嘱主题"));
    m_willTopicEdit = UiFactory::CreateLineEdit(
        QStringLiteral("留空表示不启用"), willGroup);
    willTopicRow->SetField(m_willTopicEdit);
    willLayout->addWidget(willTopicRow);

    auto* willMsgRow = new FormRow(willGroup);
    willMsgRow->SetLabel(QStringLiteral("遗嘱内容"));
    m_willMessageEdit = UiFactory::CreateLineEdit(
        QStringLiteral("异常断开时由 Broker 转发"), willGroup);
    willMsgRow->SetField(m_willMessageEdit);
    willLayout->addWidget(willMsgRow);

    auto* willQosRow = new FormRow(willGroup);
    willQosRow->SetLabel(QStringLiteral("遗嘱 QoS"));
    m_willQoSCombo = UiFactory::CreateComboBox(willGroup);
    m_willQoSCombo->addItems({ QStringLiteral("0"), QStringLiteral("1"),
                               QStringLiteral("2") });
    m_willQoSCombo->setCurrentIndex(0);
    willQosRow->SetField(m_willQoSCombo);
    willLayout->addWidget(willQosRow);

    root->addWidget(willGroup);

    // ---- 发布/订阅 ----
    auto* psGroup = UiFactory::CreateGroupBox(
        QStringLiteral("发布 / 订阅"), this);
    auto* psLayout = new QVBoxLayout(psGroup);
    psLayout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space3(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    psLayout->setSpacing(ThemeDefines::Space2());

    auto* pubTopicRow = new FormRow(psGroup);
    pubTopicRow->SetLabel(QStringLiteral("默认发布主题"));
    m_publishTopicEdit = UiFactory::CreateLineEdit(
        QStringLiteral("如 debug/tx"), psGroup);
    m_publishTopicEdit->setText(QStringLiteral("debug/tx"));
    pubTopicRow->SetField(m_publishTopicEdit);
    psLayout->addWidget(pubTopicRow);

    auto* pubQosRow = new FormRow(psGroup);
    pubQosRow->SetLabel(QStringLiteral("发布 QoS"));
    m_publishQoSCombo = UiFactory::CreateComboBox(psGroup);
    m_publishQoSCombo->addItems({ QStringLiteral("0"), QStringLiteral("1"),
                                  QStringLiteral("2") });
    m_publishQoSCombo->setCurrentIndex(0);
    pubQosRow->SetField(m_publishQoSCombo);
    psLayout->addWidget(pubQosRow);

    auto* subTopicRow = new FormRow(psGroup);
    subTopicRow->SetLabel(QStringLiteral("启动时订阅"));
    m_subscribeTopicEdit = UiFactory::CreateLineEdit(
        QStringLiteral("支持通配符 + / #"), psGroup);
    m_subscribeTopicEdit->setText(QStringLiteral("debug/rx"));
    subTopicRow->SetField(m_subscribeTopicEdit);
    psLayout->addWidget(subTopicRow);

    auto* subQosRow = new FormRow(psGroup);
    subQosRow->SetLabel(QStringLiteral("订阅 QoS"));
    m_subscribeQoSCombo = UiFactory::CreateComboBox(psGroup);
    m_subscribeQoSCombo->addItems({ QStringLiteral("0"), QStringLiteral("1"),
                                    QStringLiteral("2") });
    m_subscribeQoSCombo->setCurrentIndex(0);
    subQosRow->SetField(m_subscribeQoSCombo);
    psLayout->addWidget(subQosRow);

    root->addWidget(psGroup);
    root->addStretch();

    // ---- 信号 ----
    auto connectLine = [this](QLineEdit* e) {
        connect(e, &QLineEdit::editingFinished,
                this, &MqttConfigPanel::SigConfigChanged);
    };
    auto connectSpin = [this](QSpinBox* s) {
        connect(s, qOverload<int>(&QSpinBox::valueChanged),
                this, &MqttConfigPanel::SigConfigChanged);
    };
    auto connectCombo = [this](QComboBox* c) {
        connect(c, qOverload<int>(&QComboBox::currentIndexChanged),
                this, &MqttConfigPanel::SigConfigChanged);
    };

    connectLine(m_hostEdit);
    connectSpin(m_portSpin);
    connectLine(m_clientIdEdit);
    connectLine(m_usernameEdit);
    connectLine(m_passwordEdit);
    connectSpin(m_keepAliveSpin);
    connect(m_cleanSessionCheck, &QCheckBox::toggled,
            this, &MqttConfigPanel::SigConfigChanged);
    connect(m_autoReconnectCheck, &QCheckBox::toggled,
            this, &MqttConfigPanel::SigConfigChanged);
    connect(m_useSslCheck, &QCheckBox::toggled,
            this, &MqttConfigPanel::SigConfigChanged);
    connectLine(m_willTopicEdit);
    connectLine(m_willMessageEdit);
    connectCombo(m_willQoSCombo);
    connectLine(m_publishTopicEdit);
    connectCombo(m_publishQoSCombo);
    connectLine(m_subscribeTopicEdit);
    connectCombo(m_subscribeQoSCombo);

    // SSL 与端口联动（提示用户）
    connect(m_useSslCheck, &QCheckBox::toggled, this, [this](bool on) {
        if (on && m_portSpin->value() == 1883)
        {
            m_portSpin->setValue(8883);
        }
    });
}

/**
 * @brief 取当前配置
 */
QVariantMap MqttConfigPanel::GetConfig() const
{
    QVariantMap cfg;
    cfg.insert(QStringLiteral("host"), m_hostEdit->text().trimmed().isEmpty()
                                          ? QStringLiteral("127.0.0.1")
                                          : m_hostEdit->text().trimmed());
    cfg.insert(QStringLiteral("port"), m_portSpin->value());
    cfg.insert(QStringLiteral("clientId"), m_clientIdEdit->text().trimmed());
    cfg.insert(QStringLiteral("username"), m_usernameEdit->text());
    cfg.insert(QStringLiteral("password"), m_passwordEdit->text());
    cfg.insert(QStringLiteral("keepAliveSec"), m_keepAliveSpin->value());
    cfg.insert(QStringLiteral("cleanSession"), m_cleanSessionCheck->isChecked());
    cfg.insert(QStringLiteral("autoReconnect"), m_autoReconnectCheck->isChecked());
    cfg.insert(QStringLiteral("useSsl"), m_useSslCheck->isChecked());

    cfg.insert(QStringLiteral("willTopic"), m_willTopicEdit->text().trimmed());
    cfg.insert(QStringLiteral("willMessage"), m_willMessageEdit->text());
    cfg.insert(QStringLiteral("willQoS"), m_willQoSCombo->currentIndex());

    cfg.insert(QStringLiteral("publishTopic"),
               m_publishTopicEdit->text().trimmed().isEmpty()
                   ? QStringLiteral("debug/tx")
                   : m_publishTopicEdit->text().trimmed());
    cfg.insert(QStringLiteral("publishQoS"), m_publishQoSCombo->currentIndex());

    cfg.insert(QStringLiteral("subscribeTopic"),
               m_subscribeTopicEdit->text().trimmed());
    cfg.insert(QStringLiteral("subscribeQoS"), m_subscribeQoSCombo->currentIndex());
    return cfg;
}

/**
 * @brief 回填配置
 */
void MqttConfigPanel::SetConfig(const QVariantMap& config)
{
    auto setLine = [this, &config](QLineEdit* e, const QString& key) {
        if (config.contains(key))
        {
            e->setText(config.value(key).toString());
        }
    };
    auto setSpin = [this, &config](QSpinBox* s, const QString& key) {
        if (config.contains(key))
        {
            s->setValue(config.value(key).toInt());
        }
    };
    auto setCheck = [this, &config](QCheckBox* c, const QString& key) {
        if (config.contains(key))
        {
            c->setChecked(config.value(key).toBool());
        }
    };
    auto setCombo = [this, &config](QComboBox* c, const QString& key) {
        if (config.contains(key))
        {
            c->setCurrentIndex(config.value(key).toInt());
        }
    };

    setLine(m_hostEdit, QStringLiteral("host"));
    setSpin(m_portSpin, QStringLiteral("port"));
    setLine(m_clientIdEdit, QStringLiteral("clientId"));
    setLine(m_usernameEdit, QStringLiteral("username"));
    setLine(m_passwordEdit, QStringLiteral("password"));
    setSpin(m_keepAliveSpin, QStringLiteral("keepAliveSec"));
    setCheck(m_cleanSessionCheck, QStringLiteral("cleanSession"));
    setCheck(m_autoReconnectCheck, QStringLiteral("autoReconnect"));
    setCheck(m_useSslCheck, QStringLiteral("useSsl"));
    setLine(m_willTopicEdit, QStringLiteral("willTopic"));
    setLine(m_willMessageEdit, QStringLiteral("willMessage"));
    setCombo(m_willQoSCombo, QStringLiteral("willQoS"));
    setLine(m_publishTopicEdit, QStringLiteral("publishTopic"));
    setCombo(m_publishQoSCombo, QStringLiteral("publishQoS"));
    setLine(m_subscribeTopicEdit, QStringLiteral("subscribeTopic"));
    setCombo(m_subscribeQoSCombo, QStringLiteral("subscribeQoS"));
}

/**
 * @brief 更新订阅下拉（仅占位，订阅管理可后续扩展）
 */
void MqttConfigPanel::SetSubscribedTopics(const QStringList& topics)
{
    Q_UNUSED(topics);
}


void MqttConfigPanel::SetComponentEnable(bool enable)
{
    // 递归锁定/解锁本面板内所有子控件：
    //   Broker 连接、高级、遗嘱、发布/订阅。
    SetChildrenEnabled(this, enable);
}
