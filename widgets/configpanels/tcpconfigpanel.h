/**
 * @file tcpconfigpanel.h
 * @brief TCP 协议配置面板（Server/Client 二合一）
 *
 * 通过 SetRole 切换两种模式：
 * - Server：监听地址、监听端口、最大连接数
 * - Client：远端地址、远端端口、自动重连、重连间隔
 *
 * 通过 GetConfig 一键取回 QVariantMap。
 */

#pragma once

#include "widgets/configpanels/iconfigpanel.h"

class QLineEdit;
class QSpinBox;
class QCheckBox;
class QComboBox;
class QStackedWidget;
class QWidget;

class TcpConfigPanel : public IConfigPanel
{
    Q_OBJECT

public:
    /**
     * @brief 协议角色
     */
    enum class Role
    {
        Server,
        Client
    };

    explicit TcpConfigPanel(QWidget* parent = nullptr);
    ~TcpConfigPanel() override = default;

    /**
     * @brief 切换 Server / Client 视图
     */
    void SetRole(Role role);

    /**
     * @brief 获取当前角色
     */
    Role GetRole() const;

    // IConfigPanel
    QVariantMap GetConfig() const override;
    void        SetConfig(const QVariantMap& config) override;
    QString     GetProtocolName() const override { return QStringLiteral("TCP"); }

    void SetComponentEnable(bool enable) override;

private:
    // 角色切换 UI（Server/Client 由外部驱动，SetRole 仅切 Stack）
    QStackedWidget* m_roleStack = nullptr;

    // Server 页控件
    QWidget* m_serverPage = nullptr;
    QLineEdit* m_serverAddressEdit = nullptr;
    QSpinBox* m_serverPortSpin = nullptr;
    QSpinBox* m_serverMaxConnSpin = nullptr;

    // Client 页控件
    QWidget* m_clientPage = nullptr;
    QLineEdit* m_clientAddressEdit = nullptr;
    QSpinBox* m_clientPortSpin = nullptr;
    QCheckBox* m_clientAutoReconnectCheck = nullptr;
    QSpinBox* m_clientReconnectSpin = nullptr;

    // 共用
    Role m_role = Role::Server;
};
