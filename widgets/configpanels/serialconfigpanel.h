/**
 * @file serialconfigpanel.h
 * @brief 串口协议配置面板
 *
 * 字段：
 * - 端口名下拉（带"刷新"按钮）
 * - 波特率 / 数据位 / 校验位 / 停止位 / 流控
 * - DTR / RTS 复选
 *
 * GetConfig 返回 QVariantMap，键名与 SerialWorker 一致。
 */

#pragma once

#include <QWidget>
#include <QVariantMap>
#include <QStringList>

class QComboBox;
class QSpinBox;
class QCheckBox;
class QPushButton;
class QLabel;

class SerialConfigPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SerialConfigPanel(QWidget* parent = nullptr);
    ~SerialConfigPanel() override = default;

    /**
     * @brief 取当前所有配置
     */
    QVariantMap GetConfig() const;

    /**
     * @brief 回填配置
     */
    void SetConfig(const QVariantMap& config);

    /**
     * @brief 主动刷新端口列表（对外暴露，供按钮或外部信号调用）
     */
    void RefreshPorts();

    /**
     * @brief 由 SerialWorker 注入当前可用端口
     */
    void SetAvailablePorts(const QStringList& ports);

signals:
    /**
     * @brief 用户请求刷新端口列表
     */
    void SigRefreshRequested();
    /**
     * @brief 任何参数变化
     */
    void SigConfigChanged();

private:
    QComboBox* m_portCombo = nullptr;
    QPushButton* m_refreshBtn = nullptr;

    QComboBox* m_baudCombo = nullptr;
    QComboBox* m_dataBitsCombo = nullptr;
    QComboBox* m_parityCombo = nullptr;
    QComboBox* m_stopBitsCombo = nullptr;
    QComboBox* m_flowCombo = nullptr;

    QCheckBox* m_dtrCheck = nullptr;
    QCheckBox* m_rtsCheck = nullptr;

    QLabel* m_statusLabel = nullptr;
};
