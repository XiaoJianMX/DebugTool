/**
* @file mqttworker.h
* @brief MQTT 协议实现（基于 QtMqtt / Qt6）
*
* QtMqtt API（Qt 6.6+）：
*   - QMqttClient：负责与 Broker 建立连接、订阅、发布。
*   - QMqttSubscription：表示一个已订阅的 topic，含 messageReceived 信号。
*   - QMqttTopicName：封装主题字符串。
*   - QMqttMessage：包含 topic + payload。
*
* 配置（QVariantMap 键）：
* - "host"              QString   Broker 地址（默认 127.0.0.1）
* - "port"              quint16   Broker 端口（默认 1883）
* - "clientId"          QString   客户端 ID（默认自动生成 UUID）
* - "username"          QString   用户名（可选）
* - "password"          QString   密码（可选）
* - "cleanSession"      bool      干净会话（默认 true）
* - "keepAliveSec"      int       心跳间隔（默认 60）
* - "autoReconnect"     bool      自动重连（默认 true）
* - "useSsl"            bool      启用 SSL（默认 false）
* - "willTopic"         QString   遗嘱主题（可选）
* - "willMessage"       QString   遗嘱内容（可选）
* - "willQoS"           int       遗嘱 QoS（0/1/2）
* - "publishTopic"      QString   默认发布主题（默认 "debug/tx"）
* - "publishQoS"        int       发布 QoS（0/1/2，默认 0）
* - "subscribeTopic"    QString   启动时订阅主题（默认 "debug/rx"）
* - "subscribeQoS"      int       订阅 QoS（0/1/2，默认 0）
*
* 能力：
* - Open = 连接到 Broker（成功 → Connected）
* - Close = 断开连接
* - SendData(data) = 发布到 publishTopic
* - PublishTo(topic, data) = 临时发布
* - Subscribe(topic) / Unsubscribe(topic) = 运行时订阅管理
* - 收到 publish 时附带 fromInfo = "topic"
*/

#pragma once

#include "core/icommunication.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

class QMqttClient;
class QMqttSubscription;

class MqttWorker : public ICommunication
{
    Q_OBJECT

public:
    explicit MqttWorker(QObject* parent = nullptr);
    ~MqttWorker() override;

    // ICommunication
    bool Open(const QVariantMap& config) override;
    void Close() override;
    bool SendData(const QByteArray& data) override;
    State GetState() const override;
    QString GetTypeName() const override;

    // MQTT 专属能力

    /**
     * @brief 当前是否已连接到 Broker
     */
    bool IsConnected() const;

    /**
     * @brief Broker 描述 "host:port"
     */
    QString GetBrokerInfo() const;

    /**
     * @brief 当前已订阅主题列表
     */
    QStringList GetSubscribedTopics() const;

    /**
     * @brief 发布到指定主题
     * @param topic 目标主题
     * @param data  载荷（UTF-8 / 任意字节）
     * @param qos   QoS（0/1/2，默认 0）
     * @return true 已成功提交到 QtMqtt（实际投递由 broker 异步确认）
     */
    bool PublishTo(const QString& topic, const QByteArray& data, int qos = 0);

    /**
     * @brief 订阅主题（已订阅则忽略）
     * @param topic 主题字符串，支持通配符
     * @param qos   QoS（0/1/2，默认 0）
     * @return true 订阅请求已发送
     */
    bool Subscribe(const QString& topic, int qos = 0);

    /**
     * @brief 取消订阅
     * @param topic 主题字符串
     */
    void Unsubscribe(const QString& topic);

signals:
    /**
     * @brief 已订阅主题列表变化（添加 / 删除）
     */
    void SigSubscriptionsChanged(const QStringList& topics);

    /**
     * @brief 连接状态变化（UI 提示用）
     */
    void SigConnectionStateChanged(bool connected);

private slots:
    void SlotConnected();
    void SlotDisconnected();
    void SlotErrorChanged();
    void SlotMessageReceived(const QByteArray& payload,
                             const QString& topic);

private:
    /**
     * @brief 把 QVariantMap 应用到 QMqttClient
     */
    bool ApplyConfig(const QVariantMap& config);

    /**
     * @brief 设置遗嘱（Last Will）
     */
    void ApplyWill();

    /**
     * @brief 同步订阅列表到 UI
     */
    void RefreshSubscriptionList();

    /** @brief QMqttClient 实例（owned） */
    QMqttClient* m_client = nullptr;

    /** @brief 当前状态 */
    State m_state = State::Disconnected;

    /** @brief Broker 地址 */
    QString m_host = QStringLiteral("127.0.0.1");
    /** @brief Broker 端口 */
    quint16 m_port = 1883;
    /** @brief 用户名 */
    QString m_username;
    /** @brief 密码 */
    QString m_password;
    /** @brief 客户端 ID */
    QString m_clientId;
    /** @brief 心跳间隔（秒） */
    int m_keepAliveSec = 60;
    /** @brief 是否使用 SSL */
    bool m_useSsl = false;
    /** @brief 干净会话 */
    bool m_cleanSession = true;
    /** @brief 自动重连 */
    bool m_autoReconnect = true;

    /** @brief 遗嘱主题 */
    QString m_willTopic;
    /** @brief 遗嘱内容 */
    QString m_willMessage;
    /** @brief 遗嘱 QoS */
    int m_willQoS = 0;

    /** @brief 默认发布主题 */
    QString m_publishTopic = QStringLiteral("debug/tx");
    /** @brief 发布 QoS */
    int m_publishQoS = 0;

    /** @brief 启动时订阅主题 */
    QString m_subscribeTopic = QStringLiteral("debug/rx");
    /** @brief 启动时订阅 QoS */
    int m_subscribeQoS = 0;

    /** @brief 当前已订阅的 topic → subscription 句柄 */
    QHash<QString, QMqttSubscription*> m_subscriptions;
};
