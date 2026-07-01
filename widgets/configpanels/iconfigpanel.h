/**
* @file iconfigpanel.h
* @brief 协议配置面板的统一抽象基类
*
* 所有配置面板（TCP / UDP / MQTT / Modbus / Serial）继承本接口，
* MainWindow 可以通过 IConfigPanel* 一视同仁地：
* - 调用 GetConfig() / SetConfig()
* - 拿到控件指针（Widget()）以便挂到 StackedWidget
* - 监听"配置变化"SigConfigChanged 信号
*
* 这样 SlotProtocolChanged / CollectConfig / RefreshClientTargets 等
* 不再写一长串 if-else，只要遍历一次 m_protocolMap 即可。
*/

#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QWidget>

class IConfigPanel : public QWidget
{
    Q_OBJECT

public:
    explicit IConfigPanel(QWidget* parent = nullptr) : QWidget(parent) {}
    ~IConfigPanel() override = default;

    /**
     * @brief 取当前所有配置
     */
    virtual QVariantMap GetConfig() const = 0;

    /**
     * @brief 回填配置
     */
    virtual void SetConfig(const QVariantMap& config) = 0;

    /**
     * @brief 协议类型的展示名（用于日志 / 状态栏等）
     */
    virtual QString GetProtocolName() const = 0;

    virtual void SetComponentEnable(bool enable) = 0;

signals:
    /**
     * @brief 任何参数变化
     */
    void SigConfigChanged();

protected:
    /**
     * @brief 递归地把 root 内部所有子控件的 enabled 状态置为 enable。
     *
     * 用于实现 SetComponentEnable(enable)，避免每个面板硬编码所有字段，
     * 后续新增控件也自动跟随"打开→锁住、关闭→解锁"的语义。
     *
     * @param root    起始控件（一般是 this 本身；root 自身的 enabled 不会被改）
     * @param enable  true 解锁 / false 锁定
     */
    static void SetChildrenEnabled(QWidget* root, bool enable)
    {
        if (root == nullptr) return;
        const QList<QWidget*> children = root->findChildren<QWidget*>();
        for (QWidget* w : children)
        {
            // 跳过 root 自身：面板本身要保持 enabled，否则内部子控件的
            // setEnabled(true) 在面板禁用时会被父级强制覆盖。
            if (w == root) continue;
            w->setEnabled(enable);
        }
    }
};
