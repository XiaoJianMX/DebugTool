/**
* @file mqttworker.cpp
* @brief MqttWorker 实现（基于 QtMqtt）
*/

#include "mqttworker.h"

#include <QMqttClient>
#include <QMqttSubscription>
#include <QMqttTopicName>
#include <QMqttTopicFilter>
#include <QHostAddress>
#include <QUuid>

MqttWorker::MqttWorker(QObject* parent)
    : ICommunication(parent)
    , m_client(new QMqttClient(this))
{
    // 默认配置
    m_client->setClientId(QStringLiteral("DebugAssistant-")
                           + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8));

    connect(m_client, &QMqttClient::connected,
            this, &MqttWorker::SlotConnected);
    connect(m_client, &QMqttClient::disconnected,
            this, &MqttWorker::SlotDisconnected);
    connect(m_client, &QMqttClient::errorChanged,
            this, &MqttWorker::SlotErrorChanged);
}

MqttWorker::~MqttWorker()
{
    Close();
}

/**
 * @brief 连接到 Broker
 */
bool MqttWorker::Open(const QVariantMap& config)
{
    if (m_state == State::Connected)
    {
        return true;
    }
    if (m_state == State::Connecting)
    {
        return false;
    }

    if (!ApplyConfig(config))
    {
        return false;
    }

    ApplyWill();

    m_state = State::Connecting;
    emit SigStateChanged(m_state);

    m_client->connectToHost();
    return true;
}

/**
 * @brief 断开连接
 */
void MqttWorker::Close()
{
    if (m_client != nullptr)
    {
        // 取消所有订阅
        const auto subs = m_subscriptions.values();
        for (QMqttSubscription* s : subs)
        {
            if (s != nullptr)
            {
                s->unsubscribe();
            }
        }
        m_subscriptions.clear();

        if (m_client->state() != QMqttClient::Disconnected)
        {
            m_client->disconnectFromHost();
        }
    }
    if (m_state != State::Disconnected)
    {
        m_state = State::Disconnected;
        emit SigStateChanged(m_state);
    }
    emit SigConnectionStateChanged(false);
    RefreshSubscriptionList();
}

/**
 * @brief 发布到默认主题
 */
bool MqttWorker::SendData(const QByteArray& data)
{
    return PublishTo(m_publishTopic, data, m_publishQoS);
}

/**
 * @brief 当前状态
 */
MqttWorker::State MqttWorker::GetState() const
{
    return m_state;
}

/**
 * @brief 协议显示名
 */
QString MqttWorker::GetTypeName() const
{
    return QStringLiteral("MQTT");
}

/**
 * @brief 是否已连接
 */
bool MqttWorker::IsConnected() const
{
    return m_client != nullptr
           && m_client->state() == QMqttClient::Connected;
}

/**
 * @brief Broker 信息
 */
QString MqttWorker::GetBrokerInfo() const
{
    return QStringLiteral("%1:%2").arg(m_host).arg(m_port);
}

/**
 * @brief 已订阅主题列表
 */
QStringList MqttWorker::GetSubscribedTopics() const
{
    return m_subscriptions.keys();
}

/**
 * @brief 发布到指定主题
 */
bool MqttWorker::PublishTo(const QString& topic, const QByteArray& data, int qos)
{
    if (!IsConnected())
    {
        emit SigErrorOccurred(QStringLiteral("MQTT 未连接，无法发布"));
        return false;
    }
    if (topic.isEmpty())
    {
        emit SigErrorOccurred(QStringLiteral("发布主题为空"));
        return false;
    }
    const auto rc = m_client->publish(QMqttTopicName(topic), data,
                                      static_cast<quint8>(qos));
    if (rc == -1)
    {
        emit SigErrorOccurred(QStringLiteral("发布失败：%1").arg(m_client->error()));
        return false;
    }
    emit SigBytesSent(data.size());
    return true;
}

/**
 * @brief 订阅主题
 */
bool MqttWorker::Subscribe(const QString& topic, int qos)
{
    if (!IsConnected())
    {
        emit SigErrorOccurred(QStringLiteral("MQTT 未连接，无法订阅"));
        return false;
    }
    if (topic.isEmpty()) return false;
    if (m_subscriptions.contains(topic)) return true;  // 重复订阅忽略

    auto* sub = m_client->subscribe(QMqttTopicFilter(topic),
                                     static_cast<quint8>(qos));
    if (sub == nullptr)
    {
        emit SigErrorOccurred(
            QStringLiteral("订阅失败：%1").arg(m_client->error()));
        return false;
    }
    m_subscriptions.insert(topic, sub);
    connect(sub, &QMqttSubscription::messageReceived,
            this, [this](QMqttMessage msg) {
                SlotMessageReceived(msg.payload(), msg.topic().name());
            });
    RefreshSubscriptionList();
    return true;
}

/**
 * @brief 取消订阅
 */
void MqttWorker::Unsubscribe(const QString& topic)
{
    auto it = m_subscriptions.find(topic);
    if (it == m_subscriptions.end()) return;
    QMqttSubscription* sub = it.value();
    if (sub != nullptr)
    {
        sub->unsubscribe();
        sub->deleteLater();
    }
    m_subscriptions.erase(it);
    RefreshSubscriptionList();
}

/**
 * @brief Broker 连接成功
 */
void MqttWorker::SlotConnected()
{
    m_state = State::Connected;
    emit SigStateChanged(m_state);
    emit SigConnectionStateChanged(true);

    // 自动订阅配置中指定的主题
    if (!m_subscribeTopic.isEmpty())
    {
        Subscribe(m_subscribeTopic, m_subscribeQoS);
    }
}

/**
 * @brief Broker 断开
 */
void MqttWorker::SlotDisconnected()
{
    const bool wasConnected = (m_state == State::Connected);
    m_state = State::Disconnected;
    emit SigStateChanged(m_state);
    emit SigConnectionStateChanged(false);

    if (wasConnected && m_autoReconnect && m_client != nullptr)
    {
        // QtMqtt 在 setAutoKeepAlive / connectToHost 时会按 keepAlive 自行重连；
        // 此处只做一次补偿重连尝试。
        m_state = State::Connecting;
        emit SigStateChanged(m_state);
        m_client->connectToHost();
    }
}

/**
 * @brief 错误变化
 */
void MqttWorker::SlotErrorChanged()
{
    if (m_client == nullptr) return;
    if (m_client->error() != QMqttClient::NoError)
    {
        const QString err = QStringLiteral("MQTT 错误：%1").arg(m_client->error());
        emit SigErrorOccurred(err);
        if (m_state == State::Connected)
        {
            m_state = State::Error;
            emit SigStateChanged(m_state);
        }
    }
}

/**
 * @brief 收到 publish
 */
void MqttWorker::SlotMessageReceived(const QByteArray& payload, const QString& topic)
{
    emit SigDataReceived(payload, topic);
}

/**
 * @brief 解析配置
 */
bool MqttWorker::ApplyConfig(const QVariantMap& config)
{
    m_host = config.value(QStringLiteral("host"), QStringLiteral("127.0.0.1")).toString();
    m_port = static_cast<quint16>(config.value(QStringLiteral("port"), 1883).toUInt());
    m_username = config.value(QStringLiteral("username")).toString();
    m_password = config.value(QStringLiteral("password")).toString();
    m_keepAliveSec = config.value(QStringLiteral("keepAliveSec"), 60).toInt();
    m_useSsl = config.value(QStringLiteral("useSsl"), false).toBool();
    m_cleanSession = config.value(QStringLiteral("cleanSession"), true).toBool();
    m_autoReconnect = config.value(QStringLiteral("autoReconnect"), true).toBool();

    m_willTopic = config.value(QStringLiteral("willTopic")).toString();
    m_willMessage = config.value(QStringLiteral("willMessage")).toString();
    m_willQoS = config.value(QStringLiteral("willQoS"), 0).toInt();

    m_publishTopic = config.value(QStringLiteral("publishTopic"),
                                  QStringLiteral("debug/tx")).toString();
    m_publishQoS = config.value(QStringLiteral("publishQoS"), 0).toInt();
    m_subscribeTopic = config.value(QStringLiteral("subscribeTopic"),
                                    QStringLiteral("debug/rx")).toString();
    m_subscribeQoS = config.value(QStringLiteral("subscribeQoS"), 0).toInt();

    m_clientId = config.value(QStringLiteral("clientId")).toString();
    if (m_clientId.isEmpty())
    {
        m_clientId = QStringLiteral("DebugAssistant-")
                     + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    }

    if (m_host.isEmpty())
    {
        m_state = State::Error;
        emit SigErrorOccurred(QStringLiteral("Broker 地址为空"));
        return false;
    }

    // 应用到 client
    m_client->setHostname(m_host);
    m_client->setPort(m_port);
    m_client->setClientId(m_clientId);
    m_client->setUsername(m_username);
    m_client->setPassword(m_password);
    m_client->setKeepAlive(m_keepAliveSec);
    m_client->setCleanSession(m_cleanSession);
    // SSL 由 port 3483 / tls config 决定；这里仅记 flag 备查
    return true;
}

/**
 * @brief 设置遗嘱
 */
void MqttWorker::ApplyWill()
{
    if (m_willTopic.isEmpty() || m_client == nullptr) return;
    m_client->setWillMessage(m_willMessage.toUtf8());
    m_client->setWillTopic(m_willTopic);
    m_client->setWillQoS(static_cast<quint8>(m_willQoS));
}

/**
 * @brief 同步订阅列表
 */
void MqttWorker::RefreshSubscriptionList()
{
    emit SigSubscriptionsChanged(GetSubscribedTopics());
}
