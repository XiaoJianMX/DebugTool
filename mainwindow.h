/**
 * @file mainwindow.h
 * @brief 应用主窗口（接入 TCP Server/Client 后版本）
 */

#pragma once

#include "core/icommunication.h"

#include <QMainWindow>
#include <QStringList>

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
class StatusPill;
class ICommunication;
class TcpServerWorker;
class TcpClientWorker;
class TcpConfigPanel;
class SerialWorker;
class SerialConfigPanel;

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

    QLabel* m_statusLabel = nullptr;
    QLabel* m_rxLabel = nullptr;
    QLabel* m_txLabel = nullptr;
    StatusPill* m_statusPill = nullptr;
    QAction* m_toggleThemeAction = nullptr;

    // TCP 配置面板（始终存在，protocol=TCP 时显示）
    TcpConfigPanel* m_tcpPanel = nullptr;

    // 串口配置面板
    SerialConfigPanel* m_serialPanel = nullptr;

    // 协议层 worker
    TcpServerWorker* m_tcpServer = nullptr;
    TcpClientWorker* m_tcpClient = nullptr;
    SerialWorker* m_serial = nullptr;
    ICommunication* m_activeWorker = nullptr;

    // 当前是否处于 TCP 模式
    bool m_tcpMode = true;
};
