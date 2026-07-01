/**
 * @file mainwindow.h
 * @brief 应用主窗口（接入 TCP Server/Client 后版本）
 */

#pragma once

#include "core/icommunication.h"

#include <QHash>
#include <QMainWindow>
#include <QStringList>
#include <QVector>

#include <functional>

class QComboBox;
class QStackedWidget;
class QPushButton;
class QRadioButton;
class QCheckBox;
class QPlainTextEdit;
class QTextEdit;
class QLabel;
class QSpinBox;
class QTimer;
class QGroupBox;
class LogDisplay;
class CommunicationManager;
class StatusPill;
class ICommunication;
class TcpServerWorker;
class TcpClientWorker;
class TcpConfigPanel;
class UdpWorker;
class UdpConfigPanel;
class MqttWorker;
class MqttConfigPanel;
class ModbusWorker;
class ModbusConfigPanel;
class SerialWorker;
class SerialConfigPanel;
class IConfigPanel;

/**
 * @brief 协议索引常量
 */
namespace ProtocolIndex
{
    constexpr int TcpServer = 0;
    constexpr int TcpClient = 1;
    constexpr int Udp       = 2;
    constexpr int Serial    = 3;
    constexpr int Mqtt      = 4;
    constexpr int Modbus    = 5;
    constexpr int Unknow    = -1;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    void BuildUi();
    void BuildStatusBar();
    void ConnectSignals();
    void BuildMenuBar();

    QWidget* BuildLeftPanel();
    QWidget* BuildRightPanel();

    QGroupBox* BuildNetworkGroup();
    QGroupBox* BuildReceiveGroup();
    QGroupBox* BuildSendGroup();

    void AppendLog(const QString& text, const QColor& color);

    /**
     * @brief 根据当前协议下拉与角色切换激活的 worker
     */
    void SwitchActiveWorker();

    /**
     * @brief 把当前协议面板的配置收集为 QVariantMap
     */
    QVariantMap CollectConfig() const;

    /**
     * @brief 处理打开按钮事件
     */
    void HandleOpen();
    void HandleClose();

    /**
     * @brief 刷新目标客户端下拉框
     */
    void RefreshClientTargets();

    /**
     * @brief 根据当前协议角色与客户端状态更新"断开/重连"按钮文字
     */
    void UpdateReconnectButton();

    /**
     * @brief 根据窗口宽度所属断点，重设左栏 min/max 宽度
     */
    void UpdateLeftPanelForTier();

    /**
     * @brief 通知内部panel组件进行UI失能和使能
     */
    void NotifyPanelComponentEnable(IConfigPanel *panel, bool enable);

    /**
     * @brief 返回当前激活 worker 的"端点描述"字符串
     *
     * 用查表方式替代 SlotSendClicked / RefreshClientTargets 中
     * 重复的 if-else 分发；查不到时返回 fallback。
     *
     * @param fallback m_activeWorker 为空或表内未注册时返回的值
     */
    QString CurrentEndpoint(const QString& fallback = QStringLiteral("Active")) const;

protected:
    /**
     * @brief 响应窗口尺寸变化：重算左栏宽度
     */
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void SlotProtocolChanged(int index);
    void SlotOpenClicked();
    void SlotCloseClicked();
    void SlotSendClicked();
    void SlotClearClicked();
    void SlotDataReceived(const QByteArray& data, const QString& fromInfo);
    void SlotStateChanged(ICommunication::State state);
    void SlotErrorOccurred(const QString& errorMsg);
    void SlotCounterChanged(qint64 rx, qint64 tx);
    void SlotToggleTheme();
    void SlotTcpRoleChanged();

    void SlotTcpClientListChanged(const QStringList& clients);
    void SlotTcpClientConnected(const QString& clientId);
    void SlotTcpClientDisconnected(const QString& clientId);

    void SlotSerialPortsChanged(const QStringList& ports);

    /**
     * @brief 保存当前日志区全部内容到文件
     *
     * 弹出文件选择对话框，默认目录为"桌面/文档"，默认文件名
     * debug_log_yyyyMMdd_HHmmss.txt，支持 .txt / .log 过滤器。
     * 写入失败或用户取消会通过 LogHandler 给出提示。
     */
    void SlotSaveClicked();

    /**
     * @brief 循环发送复选框状态变化
     *
     * 勾选时启动 m_loopTimer，按 m_loopIntervalSpin 间隔反复触发
     * SlotSendClicked；取消时停止。
     */
    void SlotLoopCheckToggled(bool checked);

    /**
     * @brief 循环发送时间间隔变化
     */
    void SlotLoopIntervalChanged(int valueMs);

    /**
     * @brief 循环发送 timer 到点：直接调用一次发送逻辑
     */
    void SlotLoopTimerTimeout();

    /**
     * @brief 发送模式(ASCII/HEX)切换时，把发送输入框中的内容按新模式重新格式化
     *
     * - ASCII → HEX: 把当前文本按 UTF-8 字节展开为 "31 32 33 ..."
     * - HEX → ASCII: 把当前文本按 hex 解码为字节再转 UTF-8 字符串
     *
     * 若输入框为空则什么也不做；若 HEX 模式文本不合法（奇数长度 / 非 hex 字符），
     * 给出提示并保留原文本不变。
     */
    void SlotSendModeChanged();

private:
    CommunicationManager* m_commMgr = nullptr;

    QComboBox* m_protocolCombo = nullptr;
    QStackedWidget* m_configStack = nullptr;
    QPushButton* m_openBtn = nullptr;
    QPushButton* m_closeBtn = nullptr;

    QRadioButton* m_recvAsciiRadio = nullptr;
    QRadioButton* m_recvHexRadio = nullptr;
    QCheckBox* m_logModeCheck = nullptr;
    QCheckBox* m_autoWrapCheck = nullptr;

    LogDisplay* m_logDisplay = nullptr;
    QComboBox* m_clientCombo = nullptr;
    QPlainTextEdit* m_sendEdit = nullptr;
    QRadioButton* m_sendAsciiRadio = nullptr;
    QRadioButton* m_sendHexRadio = nullptr;
    QPushButton* m_sendBtn = nullptr;
    QPushButton* m_disconnectClientBtn = nullptr;

    // 循环发送：复选框 + 时间间隔 spin + QTimer
    QCheckBox*  m_loopCheck = nullptr;
    QSpinBox*   m_loopIntervalSpin = nullptr;
    QTimer*     m_loopTimer = nullptr;

    QLabel* m_statusLabel = nullptr;
    QLabel* m_rxLabel = nullptr;
    QLabel* m_txLabel = nullptr;
    StatusPill* m_statusPill = nullptr;
    QAction* m_toggleThemeAction = nullptr;

    // TCP 配置面板（始终存在，protocol=TCP 时显示）
    TcpConfigPanel* m_tcpPanel = nullptr;

    // UDP 配置面板
    UdpConfigPanel* m_udpPanel = nullptr;

    // MQTT 配置面板
    MqttConfigPanel* m_mqttPanel = nullptr;

    // Modbus 配置面板
    ModbusConfigPanel* m_modbusPanel = nullptr;

    // 串口配置面板
    SerialConfigPanel* m_serialPanel = nullptr;

    // 协议层 worker
    TcpServerWorker* m_tcpServer = nullptr;
    TcpClientWorker* m_tcpClient = nullptr;
    UdpWorker* m_udp = nullptr;
    MqttWorker* m_mqtt = nullptr;
    ModbusWorker* m_modbus = nullptr;
    SerialWorker* m_serial = nullptr;
    ICommunication* m_activeWorker = nullptr;
    int m_protocolIndex  = ProtocolIndex::Unknow;

    // 协议资源集中管理：协议索引 -> (stack 索引, worker, panel)
    // 切换协议时直接查表，避免在 SlotProtocolChanged / CollectConfig /
    // RefreshClientTargets / SlotSendClicked 中重复写 if-else 分支。
    struct ProtocolEntry
    {
        ICommunication* worker = nullptr;     ///< 协议实现（可空）
        IConfigPanel*   panel  = nullptr;     ///< 配置面板（IConfigPanel 抽象基类）
        int             stackIndex = -1;      ///< 对应 configStack 的索引
    };
    QHash<int, ProtocolEntry> m_protocolMap;

    /**
     * @brief 反向索引：worker 指针 -> 对应的配置面板
     *
     * 让 CollectConfig 这类"已知 m_activeWorker，要拿它对应的 panel"的方法
     * 从 if-else 链（4 个协议 4 个 if）变成 O(1) 查表。
     * 与 m_protocolMap 保持一致：worker 指针是 key，panel 是 value。
     */
    QHash<ICommunication*, IConfigPanel*> m_workerToPanel;

    /**
     * @brief 当前激活 worker 的"端点信息"获取表
     *
     * 解决 SlotSendClicked 末尾、RefreshClientTargets 中重复出现的
     * `if (m_activeWorker == m_tcpClient) ... else if (m_activeWorker == m_udp) ...`
     * 这种"按 worker 指针分发"的 if-else 链。
     *
     * key   = worker 指针（同 m_activeWorker 比较）
     * value = 无参 lambda，返回该 worker 的端点描述字符串
     *         （如 "192.168.1.5:52301"、broker、串口名等）
     *
     * 表在 MainWindow 构造时一次性建好，运行时不增删。
     */
    QHash<ICommunication*, std::function<QString()>> m_endpointGetters;

    /**
     * @brief 当前激活 worker 的"目标下拉"填充动作表
     *
     * 解决 RefreshClientTargets 中"if (m_activeWorker == m_tcpServer) ... else if ..."
     * 这种按 worker 指针分发的 if-else 链。
     *
     * key   = worker 指针
     * value = 无参 lambda，执行后把 m_clientCombo 的所有项填好
     *         （TCP Server 填"所有客户端" + 客户端列表；
     *          TCP Client 填 peer 或"⏳ 等待重连…"；
     *          其他单行协议直接 addItem 一行字符串）。
     *
     * 表在 MainWindow 构造时一次性建好，运行时不增删。
     */
    QHash<ICommunication*, std::function<void()>> m_comboFillers;

    // 当前是否处于 TCP 模式
    bool m_tcpMode = true;
};
