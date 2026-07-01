/**
* @file mqttconfigpanel.h
* @brief MQTT 协议配置面板
*
* 字段分组：
* - Broker 连接：地址、端口、客户端ID、用户名/密码
* - 高级：心跳、Clean Session、自动重连、SSL
* - 遗嘱 (Last Will)：主题、内容、QoS
* - 发布/订阅：默认发布主题、订阅主题、QoS
*
* GetConfig 返回的 QVariantMap 键名与 MqttWorker::Open 一致。
*/

#pragma once

#include "widgets/configpanels/iconfigpanel.h"

class QLineEdit;
class QSpinBox;
class QCheckBox;
class QComboBox;
class QGroupBox;

class MqttConfigPanel : public IConfigPanel
{
    Q_OBJECT

public:
    explicit MqttConfigPanel(QWidget* parent = nullptr);
    ~MqttConfigPanel() override = default;

    // IConfigPanel
    QVariantMap GetConfig() const override;
    void        SetConfig(const QVariantMap& config) override;
    QString     GetProtocolName() const override { return QStringLiteral("MQTT"); }

    /**
     * @brief 把当前订阅主题写入 combo（外部在收到 SigSubscriptionsChanged 时调用）
     */
    void SetSubscribedTopics(const QStringList& topics);
    
    void SetComponentEnable(bool enable) override;

signals:
    /**
     * @brief 用户请求添加订阅（UI 文本框 → worker.Subscribe）
     */
    void SigSubscribeRequested(const QString& topic, int qos);

    /**
     * @brief 用户请求取消订阅
     */
    void SigUnsubscribeRequested(const QString& topic);

    // SigConfigChanged 由基类 IConfigPanel 提供

private:
    // Broker 连接
    QLineEdit* m_hostEdit = nullptr;
    QSpinBox* m_portSpin = nullptr;
    QLineEdit* m_clientIdEdit = nullptr;
    QLineEdit* m_usernameEdit = nullptr;
    QLineEdit* m_passwordEdit = nullptr;

    // 高级
    QSpinBox* m_keepAliveSpin = nullptr;
    QCheckBox* m_cleanSessionCheck = nullptr;
    QCheckBox* m_autoReconnectCheck = nullptr;
    QCheckBox* m_useSslCheck = nullptr;

    // 遗嘱
    QLineEdit* m_willTopicEdit = nullptr;
    QLineEdit* m_willMessageEdit = nullptr;
    QComboBox* m_willQoSCombo = nullptr;

    // 发布 / 订阅
    QLineEdit* m_publishTopicEdit = nullptr;
    QComboBox* m_publishQoSCombo = nullptr;
    QLineEdit* m_subscribeTopicEdit = nullptr;
    QComboBox* m_subscribeQoSCombo = nullptr;
};
