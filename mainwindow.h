/**
 * @file mainwindow.h
 * @brief 应用主窗口
 *
 * 布局：
 * - 左侧 320px 固定栏：网络设置 / 接收设置 / 发送设置
 * - 右侧：LogDisplay（数据日志）+ 目标下拉/断开 + 发送输入框/发送按钮
 * - 底部：状态栏（状态文字 + RX 计数 + TX 计数）
 *
 * 主窗口不直接与具体协议交互，所有收发都委托给 CommunicationManager。
 */

#pragma once

#include "core/icommunication.h"

#include <QMainWindow>

class QComboBox;
class QStackedWidget;
class QPushButton;
class QRadioButton;
class QCheckBox;
class QPlainTextEdit;
class QTextEdit;
class QLabel;
class QGroupBox;
class LogDisplay;
class CommunicationManager;

/**
 * @class MainWindow
 * @brief 应用主窗口
 *
 * 职责：
 * - 搭建 UI 骨架
 * - 把 UI 事件翻译为对 CommunicationManager 的调用
 * - 把 CommunicationManager 反馈的事件落到 UI（日志/状态/计数）
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief 构造主窗口
     * @param parent 父窗口
     */
    explicit MainWindow(QWidget* parent = nullptr);

    /** @brief 析构 */
    ~MainWindow() override;

private:
    /** @brief 构建整体 UI（中央窗口 + 状态栏） */
    void BuildUi();
    /** @brief 构建状态栏（状态文字 + RX + TX） */
    void BuildStatusBar();
    /** @brief 绑定信号槽 */
    void ConnectSignals();

    /** @brief 构建左侧配置面板 */
    QWidget* BuildLeftPanel();
    /** @brief 构建右侧日志 + 发送面板 */
    QWidget* BuildRightPanel();

    /** @brief 构建"网络设置"分组：协议下拉 + 动态配置栈 + 打开/关闭 */
    QGroupBox* BuildNetworkGroup();
    /** @brief 构建"接收设置"分组：ASCII/HEX + 复选项 */
    QGroupBox* BuildReceiveGroup();
    /** @brief 构建"发送设置"分组：ASCII/HEX + 转义/循环 + 快捷按钮 */
    QGroupBox* BuildSendGroup();

    /**
     * @brief 统一日志追加入口
     * @param text  内容
     * @param color 颜色
     */
    void AppendLog(const QString& text, const QColor& color);

private slots:
    /**
     * @brief 协议下拉切换
     * @param index 新索引
     */
    void SlotProtocolChanged(int index);

    /** @brief "打开"按钮：调用 CommunicationManager::OpenCurrent */
    void SlotOpenClicked();
    /** @brief "关闭"按钮：调用 CommunicationManager::CloseCurrent */
    void SlotCloseClicked();
    /** @brief "发送"按钮：解析输入框并通过管理器发送 */
    void SlotSendClicked();
    /** @brief 日志面板"清除"按钮：清空日志与计数 */
    void SlotClearClicked();

    /**
     * @brief 处理接收数据：写入日志面板
     */
    void SlotDataReceived(const QByteArray& data, const QString& fromInfo);

    /**
     * @brief 处理状态变化：刷新状态栏 + 系统日志
     */
    void SlotStateChanged(ICommunication::State state);

    /**
     * @brief 处理错误：状态栏与错误日志
     */
    void SlotErrorOccurred(const QString& errorMsg);

    /**
     * @brief 处理收发计数变化：刷新状态栏
     */
    void SlotCounterChanged(qint64 rx, qint64 tx);

private:
    /** @brief 通信管理器（单例指针，仅使用不拥有） */
    CommunicationManager* m_commMgr = nullptr;

    // ==== 左侧控件 ====
    /** @brief 协议类型下拉 */
    QComboBox* m_protocolCombo = nullptr;
    /** @brief 不同协议配置面板堆栈（阶段二/三/四 完善） */
    QStackedWidget* m_configStack = nullptr;
    /** @brief 打开按钮 */
    QPushButton* m_openBtn = nullptr;
    /** @brief 关闭按钮（默认禁用） */
    QPushButton* m_closeBtn = nullptr;

    /** @brief 接收格式：ASCII 单选 */
    QRadioButton* m_recvAsciiRadio = nullptr;
    /** @brief 接收格式：HEX 单选 */
    QRadioButton* m_recvHexRadio = nullptr;
    /** @brief 日志模式复选 */
    QCheckBox* m_logModeCheck = nullptr;
    /** @brief 自动换行复选 */
    QCheckBox* m_autoWrapCheck = nullptr;

    // ==== 右侧控件 ====
    /** @brief 三色日志显示组件 */
    LogDisplay* m_logDisplay = nullptr;
    /** @brief 目标客户端下拉（TCP Server 模式用） */
    QComboBox* m_clientCombo = nullptr;
    /** @brief 发送输入框 */
    QPlainTextEdit* m_sendEdit = nullptr;
    /** @brief 发送格式：ASCII 单选 */
    QRadioButton* m_sendAsciiRadio = nullptr;
    /** @brief 发送格式：HEX 单选 */
    QRadioButton* m_sendHexRadio = nullptr;
    /** @brief 发送按钮 */
    QPushButton* m_sendBtn = nullptr;

    // ==== 状态栏 ====
    /** @brief 状态文字 */
    QLabel* m_statusLabel = nullptr;
    /** @brief RX 计数 */
    QLabel* m_rxLabel = nullptr;
    /** @brief TX 计数 */
    QLabel* m_txLabel = nullptr;
};
