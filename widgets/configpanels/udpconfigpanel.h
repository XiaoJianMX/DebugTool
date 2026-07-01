/**
* @file udpconfigpanel.h
* @brief UDP 协议配置面板
*
* 字段：
* - 本地绑定：地址、端口（0 = 系统分配）
* - 默认远端：地址、端口
* - 高级：启用广播、加入多播组、多播地址、TTL
*
* GetConfig 返回的 QVariantMap 键名与 UdpWorker::Open 一致。
*/

#pragma once

#include "widgets/configpanels/iconfigpanel.h"

class QLineEdit;
class QSpinBox;
class QCheckBox;
class QGroupBox;
class QLabel;

class UdpConfigPanel : public IConfigPanel
{
    Q_OBJECT

public:
    explicit UdpConfigPanel(QWidget* parent = nullptr);
    ~UdpConfigPanel() override = default;

    // IConfigPanel
    QVariantMap GetConfig() const override;
    void        SetConfig(const QVariantMap& config) override;
    QString     GetProtocolName() const override { return QStringLiteral("UDP"); }

    void SetComponentEnable(bool enable) override;

private:
    // 本地绑定
    QLineEdit* m_localAddressEdit = nullptr;
    QSpinBox* m_localPortSpin = nullptr;

    // 默认远端
    QLineEdit* m_remoteAddressEdit = nullptr;
    QSpinBox* m_remotePortSpin = nullptr;

    // 高级
    QCheckBox* m_broadcastCheck = nullptr;
    QCheckBox* m_multicastCheck = nullptr;
    QLineEdit* m_multicastAddressEdit = nullptr;
    QSpinBox* m_ttlSpin = nullptr;

    // 提示
    QLabel* m_hintLabel = nullptr;
};
