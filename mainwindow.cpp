/**
 * @file mainwindow.cpp
 * @brief MainWindow 实现（接入 TCP Server/Client）
 */

#include "mainwindow.h"
#include "core/communicationmanager.h"
#include "core/dataformatter.h"
#include "core/loghandler.h"
#include "protocols/serialworker.h"
#include "protocols/tcpclientworker.h"
#include "protocols/tcpserverworker.h"
#include "widgets/components/formrow.h"
#include "widgets/components/statuspill.h"
#include "widgets/components/uifactory.h"
#include "widgets/configpanels/serialconfigpanel.h"
#include "widgets/configpanels/tcpconfigpanel.h"
#include "widgets/logdisplay.h"
#include "widgets/theme/responsiveutils.h"
#include "widgets/theme/themedefines.h"
#include "widgets/theme/thememanager.h"

#include <QAction>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_commMgr(CommunicationManager::Instance())
    , m_tcpServer(new TcpServerWorker(this))
    , m_tcpClient(new TcpClientWorker(this))
    , m_serial(new SerialWorker(this))
{
    setWindowTitle(QStringLiteral("网络调试助手 V1.0.0"));

    ThemeManager::Instance()->LoadMode();
    ThemeManager::Instance()->ApplyTo(qApp);

    const QSize size = ResponsiveUtils::ComputeWindowSize(
        QGuiApplication::primaryScreen()->size());
    resize(size);

    BuildUi();
    BuildMenuBar();
    BuildStatusBar();
    ConnectSignals();

    // 默认激活 TCP Server
    m_activeWorker = m_tcpServer;
    m_commMgr->SetActiveWorker(m_activeWorker);

    LogHandler::Instance()->Log(QStringLiteral("调试助手已启动"));
    m_commMgr->ResetCounter();
    RefreshClientTargets();
}

MainWindow::~MainWindow()
{
    if (m_commMgr != nullptr && m_commMgr->GetActiveWorker() == m_activeWorker)
    {
        m_commMgr->SetActiveWorker(nullptr);
    }
}

void MainWindow::BuildUi()
{
    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralWidget"));
    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(
        ThemeDefines::Space3(), ThemeDefines::Space3(),
        ThemeDefines::Space3(), ThemeDefines::Space3());
    rootLayout->setSpacing(ThemeDefines::Space3());

    auto* leftPanel = BuildLeftPanel();
    auto* rightPanel = BuildRightPanel();
    rootLayout->addWidget(leftPanel, 0);
    rootLayout->addWidget(rightPanel, 1);

    setCentralWidget(central);
}

void MainWindow::BuildMenuBar()
{
    auto* viewMenu = menuBar()->addMenu(QStringLiteral("视图"));
    m_toggleThemeAction = new QAction(QStringLiteral("切换深色主题"), this);
    m_toggleThemeAction->setCheckable(true);
    m_toggleThemeAction->setChecked(ThemeManager::Instance()->GetMode() == ThemeDefines::Mode::Dark);
    viewMenu->addAction(m_toggleThemeAction);
}

QWidget* MainWindow::BuildLeftPanel()
{
    auto* widget = new QWidget(this);
    widget->setObjectName(QStringLiteral("leftPanel"));
    const int screenW = QGuiApplication::primaryScreen() != nullptr
                            ? QGuiApplication::primaryScreen()->size().width()
                            : ThemeDefines::WindowDefaultWidth();
    const int panelWidth = ResponsiveUtils::LeftPanelWidthFor(screenW);
    widget->setFixedWidth(panelWidth);

    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(ThemeDefines::Space3());

    layout->addWidget(BuildNetworkGroup());
    layout->addWidget(BuildReceiveGroup());
    layout->addWidget(BuildSendGroup());
    layout->addStretch();

    return widget;
}

QGroupBox* MainWindow::BuildNetworkGroup()
{
    auto* group = UiFactory::CreateGroupBox(QStringLiteral("网络设置"), this);
    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(
        ThemeDefines::Space3(), ThemeDefines::Space4(),
        ThemeDefines::Space3(), ThemeDefines::Space3());
    layout->setSpacing(ThemeDefines::Space2());

    auto* protocolRow = new QHBoxLayout;
    auto* protocolLabel = UiFactory::CreateLabel(QStringLiteral("协议类型："), group);
    protocolRow->addWidget(protocolLabel);
    m_protocolCombo = UiFactory::CreateComboBox(group);
    m_protocolCombo->addItems({
        QStringLiteral("TCP Server"),
        QStringLiteral("TCP Client"),
        QStringLiteral("UDP"),
        QStringLiteral("Serial"),
        QStringLiteral("MQTT"),
        QStringLiteral("Modbus")
    });
    protocolRow->addWidget(m_protocolCombo, 1);
    layout->addLayout(protocolRow);

    // 配置栈
    // 索引设计：
    //   0 = TCP 面板（Server/Client 共用，靠 SetRole 切换）
    //   1 = UDP 占位
    //   2 = Serial 面板
    //   3 = MQTT 占位
    //   4 = Modbus 占位
    m_configStack = new QStackedWidget(group);

    // TCP 面板（始终位于 stack index 0）
    m_tcpPanel = new TcpConfigPanel(group);
    m_tcpPanel->SetRole(TcpConfigPanel::Role::Server);
    m_configStack->addWidget(m_tcpPanel);

    // UDP 占位
    auto* udpPlaceholder = UiFactory::CreateLabel(
        QStringLiteral("【UDP 配置面板】\n后续阶段完善"), group, QStringLiteral("muted"));
    udpPlaceholder->setAlignment(Qt::AlignCenter);
    udpPlaceholder->setMinimumHeight(140);
    m_configStack->addWidget(udpPlaceholder);

    // Serial 面板（stack index 2）
    m_serialPanel = new SerialConfigPanel(group);
    m_configStack->addWidget(m_serialPanel);

    // MQTT 占位
    auto* mqttPlaceholder = UiFactory::CreateLabel(
        QStringLiteral("【MQTT 配置面板】\n后续阶段完善"), group, QStringLiteral("muted"));
    mqttPlaceholder->setAlignment(Qt::AlignCenter);
    mqttPlaceholder->setMinimumHeight(140);
    m_configStack->addWidget(mqttPlaceholder);

    // Modbus 占位
    auto* modbusPlaceholder = UiFactory::CreateLabel(
        QStringLiteral("【Modbus 配置面板】\n后续阶段完善"), group, QStringLiteral("muted"));
    modbusPlaceholder->setAlignment(Qt::AlignCenter);
    modbusPlaceholder->setMinimumHeight(140);
    m_configStack->addWidget(modbusPlaceholder);

    layout->addWidget(m_configStack);

    auto* btnRow = new QHBoxLayout;
    m_openBtn = UiFactory::CreateButton(QStringLiteral("打开"), group,
                                        UiFactory::ButtonVariant::Primary);
    m_closeBtn = UiFactory::CreateButton(QStringLiteral("关闭"), group,
                                         UiFactory::ButtonVariant::Default);
    m_closeBtn->setEnabled(false);
    btnRow->addWidget(m_openBtn);
    btnRow->addWidget(m_closeBtn);
    btnRow->addStretch();
    layout->addLayout(btnRow);

    return group;
}

QGroupBox* MainWindow::BuildReceiveGroup()
{
    auto* group = UiFactory::CreateGroupBox(QStringLiteral("接收设置"), this);
    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(
        ThemeDefines::Space3(), ThemeDefines::Space4(),
        ThemeDefines::Space3(), ThemeDefines::Space3());
    layout->setSpacing(ThemeDefines::Space2());

    auto* modeRow = new QHBoxLayout;
    m_recvAsciiRadio = UiFactory::CreateRadioButton(QStringLiteral("ASCII"), group);
    m_recvHexRadio = UiFactory::CreateRadioButton(QStringLiteral("HEX"), group);
    m_recvAsciiRadio->setChecked(true);
    modeRow->addWidget(m_recvAsciiRadio);
    modeRow->addWidget(m_recvHexRadio);
    modeRow->addStretch();
    layout->addLayout(modeRow);

    m_logModeCheck = UiFactory::CreateCheckBox(QStringLiteral("日志模式"), group);
    m_autoWrapCheck = UiFactory::CreateCheckBox(QStringLiteral("自动换行"), group);
    layout->addWidget(m_logModeCheck);
    layout->addWidget(m_autoWrapCheck);

    return group;
}

QGroupBox* MainWindow::BuildSendGroup()
{
    auto* group = UiFactory::CreateGroupBox(QStringLiteral("发送设置"), this);
    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(
        ThemeDefines::Space3(), ThemeDefines::Space4(),
        ThemeDefines::Space3(), ThemeDefines::Space3());
    layout->setSpacing(ThemeDefines::Space2());

    auto* modeRow = new QHBoxLayout;
    m_sendAsciiRadio = UiFactory::CreateRadioButton(QStringLiteral("ASCII"), group);
    m_sendHexRadio = UiFactory::CreateRadioButton(QStringLiteral("HEX"), group);
    m_sendAsciiRadio->setChecked(true);
    modeRow->addWidget(m_sendAsciiRadio);
    modeRow->addWidget(m_sendHexRadio);
    modeRow->addStretch();
    layout->addLayout(modeRow);

    auto* escapeCheck = UiFactory::CreateCheckBox(QStringLiteral("解析转义字符"), group);
    auto* loopCheck = UiFactory::CreateCheckBox(QStringLiteral("循环发送"), group);
    layout->addWidget(escapeCheck);
    layout->addWidget(loopCheck);

    auto* shortcutRow = new QHBoxLayout;
    auto* shortcutBtn = UiFactory::CreateButton(QStringLiteral("快捷指令"), group,
                                               UiFactory::ButtonVariant::Ghost);
    auto* historyBtn = UiFactory::CreateButton(QStringLiteral("历史记录"), group,
                                              UiFactory::ButtonVariant::Ghost);
    shortcutRow->addWidget(shortcutBtn);
    shortcutRow->addWidget(historyBtn);
    shortcutRow->addStretch();
    layout->addLayout(shortcutRow);

    return group;
}

QWidget* MainWindow::BuildRightPanel()
{
    auto* widget = new QWidget(this);
    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(ThemeDefines::Space2());

    auto* titleBar = new QHBoxLayout;
    auto* titleLabel = UiFactory::CreateLabel(QStringLiteral("数据日志  V1.0.0"), widget);
    auto font = titleLabel->font();
    font.setBold(true);
    font.setPointSize(ThemeDefines::FontSizeH0());
    titleLabel->setFont(font);
    titleBar->addWidget(titleLabel);
    titleBar->addStretch();
    layout->addLayout(titleBar);

    m_logDisplay = new LogDisplay(widget);
    layout->addWidget(m_logDisplay, 1);

    // 目标选择 + 断开指定客户端
    auto* sendBar = new QHBoxLayout;
    sendBar->addWidget(UiFactory::CreateLabel(QStringLiteral("目标:"), widget));
    m_clientCombo = UiFactory::CreateComboBox(widget);
    m_clientCombo->setEditable(false);
    m_clientCombo->addItem(QStringLiteral("所有客户端"));
    sendBar->addWidget(m_clientCombo);
    m_disconnectClientBtn = UiFactory::CreateButton(QStringLiteral("断开"), widget,
                                                    UiFactory::ButtonVariant::Danger,
                                                    ThemeDefines::Size::Sm);
    sendBar->addWidget(m_disconnectClientBtn);
    sendBar->addStretch();
    layout->addLayout(sendBar);

    auto* editRow = new QHBoxLayout;
    m_sendEdit = UiFactory::CreatePlainTextEdit(QStringLiteral("在此输入要发送的内容..."), widget);
    m_sendEdit->setMaximumHeight(ThemeDefines::ControlHeightLg() * 3);
    editRow->addWidget(m_sendEdit, 1);
    m_sendBtn = UiFactory::CreateButton(QStringLiteral("发送"), widget,
                                        UiFactory::ButtonVariant::Primary,
                                        ThemeDefines::Size::Lg);
    editRow->addWidget(m_sendBtn);
    layout->addLayout(editRow);

    return widget;
}

void MainWindow::BuildStatusBar()
{
    m_statusPill = new StatusPill(this);
    m_statusPill->SetText(QStringLiteral("● 就绪"));
    m_statusLabel = new QLabel(QStringLiteral(" "), this);
    m_rxLabel = new QLabel(QStringLiteral("RX: 0"), this);
    m_txLabel = new QLabel(QStringLiteral("TX: 0"), this);
    m_rxLabel->setProperty("role", QStringLiteral("counter"));
    m_txLabel->setProperty("role", QStringLiteral("counter"));

    statusBar()->addWidget(m_statusPill);
    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_rxLabel);
    statusBar()->addPermanentWidget(m_txLabel);
}

void MainWindow::ConnectSignals()
{
    connect(m_protocolCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MainWindow::SlotProtocolChanged);

    connect(m_openBtn, &QPushButton::clicked, this, &MainWindow::SlotOpenClicked);
    connect(m_closeBtn, &QPushButton::clicked, this, &MainWindow::SlotCloseClicked);
    connect(m_sendBtn, &QPushButton::clicked, this, &MainWindow::SlotSendClicked);
    connect(m_logDisplay, &LogDisplay::SigClearClicked, this, &MainWindow::SlotClearClicked);

    connect(m_commMgr, &CommunicationManager::SigDataReceived,
            this, &MainWindow::SlotDataReceived);
    connect(m_commMgr, &CommunicationManager::SigStateChanged,
            this, &MainWindow::SlotStateChanged);
    connect(m_commMgr, &CommunicationManager::SigErrorOccurred,
            this, &MainWindow::SlotErrorOccurred);
    connect(m_commMgr, &CommunicationManager::SigCounterChanged,
            this, &MainWindow::SlotCounterChanged);

    connect(LogHandler::Instance(), &LogHandler::SigLogAppended, this,
            [this](const QString& text, int /*level*/) {
                m_logDisplay->AppendSystem(text);
            });

    if (m_toggleThemeAction != nullptr)
    {
        connect(m_toggleThemeAction, &QAction::toggled, this, &MainWindow::SlotToggleTheme);
    }

    // TCP Server 客户端列表变化
    connect(m_tcpServer, &TcpServerWorker::SigClientListChanged,
            this, &MainWindow::SlotTcpClientListChanged);
    connect(m_tcpServer, &TcpServerWorker::SigClientConnected,
            this, &MainWindow::SlotTcpClientConnected);
    connect(m_tcpServer, &TcpServerWorker::SigClientDisconnected,
            this, &MainWindow::SlotTcpClientDisconnected);

    // 右侧"断开 / 重连"按钮：行为按当前角色切换
    connect(m_disconnectClientBtn, &QPushButton::clicked, this, [this]() {
        if (!m_tcpMode) return;
        if (m_tcpPanel->GetRole() == TcpConfigPanel::Role::Server)
        {
            // Server：按目标下拉断开指定客户端（"所有客户端" 索引 0 时不做任何事）
            if (m_clientCombo->currentIndex() <= 0) return;
            const QString id = m_clientCombo->currentText();
            m_tcpServer->DisconnectClient(id);
        }
        else
        {
            // Client：根据当前状态决定"立即重连"还是"取消重连"
            if (m_tcpClient->IsReconnectScheduled())
            {
                m_tcpClient->StopReconnect();
                LogHandler::Instance()->Log(QStringLiteral("已取消重连"));
            }
            else
            {
                m_tcpClient->ReconnectNow();
                LogHandler::Instance()->Log(QStringLiteral("手动触发重连"));
            }
        }
    });

    // TCP Client 重连状态变化 → 刷新按钮文字
    connect(m_tcpClient, &TcpClientWorker::SigReconnectStateChanged,
            this, [this](bool scheduled) {
                if (m_tcpPanel != nullptr
                    && m_tcpPanel->GetRole() == TcpConfigPanel::Role::Client)
                {
                    m_disconnectClientBtn->setText(
                        scheduled ? QStringLiteral("取消重连") : QStringLiteral("重连"));
                }
            });

    // TCP 角色变化
    if (m_tcpPanel != nullptr)
    {
        connect(m_tcpPanel, &TcpConfigPanel::SigConfigChanged,
                this, &MainWindow::SlotTcpRoleChanged);
    }

    // Serial 端口列表变化
    connect(m_serial, &SerialWorker::SigPortListChanged,
            this, &MainWindow::SlotSerialPortsChanged);
    if (m_serialPanel != nullptr)
    {
        connect(m_serialPanel, &SerialConfigPanel::SigRefreshRequested, this, [this]() {
            m_serialPanel->RefreshPorts();
        });
    }
}

void MainWindow::AppendLog(const QString& text, const QColor& color)
{
    m_logDisplay->AppendText(text, color);
}

/**
 * @brief 协议下拉切换：根据索引切换 active worker 与可见面板
 */
void MainWindow::SlotProtocolChanged(int index)
{
    m_tcpMode = (index == ProtocolIndex::TcpServer || index == ProtocolIndex::TcpClient);

    // 把协议下拉 index 映射到 StackedWidget index：
    //   协议 0,1 (TCP)   -> stack 0
    //   协议 2   (UDP)    -> stack 1
    //   协议 3   (Serial) -> stack 2
    //   协议 4   (MQTT)   -> stack 3
    //   协议 5   (Modbus) -> stack 4
    int stackIndex = 0;
    if (index == ProtocolIndex::TcpServer || index == ProtocolIndex::TcpClient)
    {
        stackIndex = 0;
    }
    else if (index == ProtocolIndex::Udp)
    {
        stackIndex = 1;
    }
    else if (index == ProtocolIndex::Serial)
    {
        stackIndex = 2;
    }
    else if (index == ProtocolIndex::Mqtt)
    {
        stackIndex = 3;
    }
    else if (index == ProtocolIndex::Modbus)
    {
        stackIndex = 4;
    }
    m_configStack->setCurrentIndex(stackIndex);

    if (index == ProtocolIndex::TcpServer)
    {
        m_tcpPanel->SetRole(TcpConfigPanel::Role::Server);
        m_activeWorker = m_tcpServer;
    }
    else if (index == ProtocolIndex::TcpClient)
    {
        m_tcpPanel->SetRole(TcpConfigPanel::Role::Client);
        m_activeWorker = m_tcpClient;
    }
    else if (index == ProtocolIndex::Serial)
    {
        m_activeWorker = m_serial;
        // 切到串口时主动刷一次端口列表
        if (m_serialPanel != nullptr)
        {
            m_serialPanel->RefreshPorts();
        }
    }
    else
    {
        m_activeWorker = nullptr;
    }

    if (m_activeWorker != nullptr)
    {
        m_commMgr->SetActiveWorker(m_activeWorker);
    }
    else
    {
        m_commMgr->SetActiveWorker(nullptr);
    }

    RefreshClientTargets();
    LogHandler::Instance()->Log(
        QStringLiteral("切换协议：%1").arg(m_protocolCombo->currentText()));
}

void MainWindow::SlotOpenClicked()
{
    HandleOpen();
}

void MainWindow::SlotCloseClicked()
{
    HandleClose();
}

/**
 * @brief 打开：按当前协议收集配置并调用 worker.Open
 */
void MainWindow::HandleOpen()
{
    if (m_activeWorker == nullptr)
    {
        LogHandler::Instance()->Log(QStringLiteral("当前协议尚未实现"), LogHandler::LogLevel::Warning);
        return;
    }

    const QVariantMap config = CollectConfig();
    if (m_commMgr->OpenCurrent(config))
    {
        m_openBtn->setEnabled(false);
        m_closeBtn->setEnabled(true);
    }
}

/**
 * @brief 关闭
 */
void MainWindow::HandleClose()
{
    m_commMgr->CloseCurrent();
    m_openBtn->setEnabled(true);
    m_closeBtn->setEnabled(false);
    RefreshClientTargets();
}

/**
 * @brief 发送：解析输入并按目标下拉定向 / 广播
 */
void MainWindow::SlotSendClicked()
{
    if (m_activeWorker == nullptr)
    {
        LogHandler::Instance()->Log(QStringLiteral("当前协议尚未实现"), LogHandler::LogLevel::Warning);
        return;
    }

    const QString text = m_sendEdit->toPlainText();
    if (text.isEmpty())
    {
        return;
    }

    QByteArray data;
    if (m_sendHexRadio->isChecked())
    {
        data = DataFormatter::HexToBytes(text);
        if (data.isEmpty())
        {
            LogHandler::Instance()->Log(QStringLiteral("HEX 内容格式错误"), LogHandler::LogLevel::Error);
            return;
        }
    }
    else
    {
        data = text.toUtf8();
    }

    // TCP Server 支持定向发送
    if (m_tcpMode && m_tcpPanel->GetRole() == TcpConfigPanel::Role::Server
        && m_activeWorker == m_tcpServer)
    {
        const int idx = m_clientCombo->currentIndex();
        if (idx <= 0)
        {
            m_tcpServer->SendData(data);
            m_logDisplay->AppendSend(
                DataFormatter::FormatSendLog(data, QStringLiteral("ALL"), false));
        }
        else
        {
            const QString id = m_clientCombo->currentText();
            const bool ok = m_tcpServer->SendToClient(id, data);
            if (ok)
            {
                m_logDisplay->AppendSend(
                    DataFormatter::FormatSendLog(data, id, false));
            }
            else
            {
                LogHandler::Instance()->Log(
                    QStringLiteral("发送到 %1 失败").arg(id), LogHandler::LogLevel::Error);
            }
        }
        return;
    }

    // 其他情况走 Manager 通用发送
    if (m_commMgr->Send(data))
    {
        const QString peer = (m_activeWorker == m_tcpClient)
                                 ? m_tcpClient->GetPeerInfo()
                                 : QStringLiteral("Active");
        m_logDisplay->AppendSend(
            DataFormatter::FormatSendLog(data, peer, false));
    }
}

void MainWindow::SlotClearClicked()
{
    m_logDisplay->ClearAll();
    m_commMgr->ResetCounter();
}

void MainWindow::SlotDataReceived(const QByteArray& data, const QString& fromInfo)
{
    m_logDisplay->AppendRecv(DataFormatter::FormatReceiveLog(data, fromInfo, false));
}

void MainWindow::SlotStateChanged(ICommunication::State state)
{
    StatusPill::Kind kind = StatusPill::Kind::Neutral;
    QString text;
    switch (state)
    {
        case ICommunication::State::Disconnected:
            kind = StatusPill::Kind::Neutral;
            text = QStringLiteral("● 已断开");
            break;
        case ICommunication::State::Connecting:
            kind = StatusPill::Kind::Warning;
            text = QStringLiteral("● 连接中...");
            break;
        case ICommunication::State::Connected:
            kind = StatusPill::Kind::Success;
            text = QStringLiteral("● 已连接");
            break;
        case ICommunication::State::Error:
            kind = StatusPill::Kind::Danger;
            text = QStringLiteral("● 错误");
            break;
    }
    m_statusPill->SetKind(kind);
    m_statusPill->SetText(text);

    // 同步右侧"断开/重连"按钮文字
    UpdateReconnectButton();

    // 状态变化时统一刷新目标下拉（Server/Client 都受益）
    RefreshClientTargets();

    // 状态进入 Connected 时刷新一次客户端列表（Server 视角）
    if (state == ICommunication::State::Connected)
    {
        RefreshClientTargets();
    }
    else if (state == ICommunication::State::Disconnected)
    {
        RefreshClientTargets();
    }
    LogHandler::Instance()->Log(QStringLiteral("状态变更：%1").arg(text));
}

void MainWindow::SlotErrorOccurred(const QString& errorMsg)
{
    LogHandler::Instance()->Log(errorMsg, LogHandler::LogLevel::Error);
    m_statusLabel->setText(errorMsg);
}

void MainWindow::SlotCounterChanged(qint64 rx, qint64 tx)
{
    m_rxLabel->setText(QStringLiteral("RX: %1").arg(rx));
    m_txLabel->setText(QStringLiteral("TX: %1").arg(tx));
}

void MainWindow::SlotToggleTheme()
{
    const bool toDark = m_toggleThemeAction != nullptr && m_toggleThemeAction->isChecked();
    ThemeManager::Instance()->SetMode(toDark ? ThemeDefines::Mode::Dark
                                             : ThemeDefines::Mode::Light);
    // 强制重 polish：QMenuBar/QMenu/QStatusBar 在 Windows 默认走系统渲染，
    // 仅替换 QSS 字符串时可能不刷新，需要对整个 mainWindow 重新走 polish 流程。
    QStyle* st = style();
    st->unpolish(this);
    st->polish(this);
    if (menuWidget() != nullptr)
    {
        st->unpolish(menuWidget());
        st->polish(menuWidget());
    }
    if (statusBar() != nullptr)
    {
        st->unpolish(statusBar());
        st->polish(statusBar());
    }
    update();
}

void MainWindow::SlotTcpRoleChanged()
{
    // 角色变化时只刷新目标下拉（配置联动由面板内部完成）
    RefreshClientTargets();
}

void MainWindow::SlotTcpClientListChanged(const QStringList& clients)
{
    Q_UNUSED(clients);
    RefreshClientTargets();
}

void MainWindow::SlotTcpClientConnected(const QString& clientId)
{
    LogHandler::Instance()->Log(QStringLiteral("客户端已连接：%1").arg(clientId));
}

void MainWindow::SlotTcpClientDisconnected(const QString& clientId)
{
    LogHandler::Instance()->Log(QStringLiteral("客户端已断开：%1").arg(clientId));
}

/**
 * @brief 收集当前协议面板配置
 */
QVariantMap MainWindow::CollectConfig() const
{
    if (m_tcpMode)
    {
        return m_tcpPanel->GetConfig();
    }
    return QVariantMap();
}

/**
 * @brief 刷新目标客户端下拉
 * - TCP Server：所有已连接 client + "所有客户端"
 * - TCP Client：远端地址:端口
 * - 其他：单一项 "Active"
 */
void MainWindow::RefreshClientTargets()
{
    m_clientCombo->clear();

    if (m_activeWorker == nullptr)
    {
        m_clientCombo->addItem(QStringLiteral("未连接"));
        return;
    }

    if (m_activeWorker == m_tcpServer)
    {
        m_clientCombo->addItem(QStringLiteral("所有客户端"));
        const QStringList clients = m_tcpServer->GetClientList();
        m_clientCombo->addItems(clients);
    }
    else if (m_activeWorker == m_tcpClient)
    {
        const QString peer = m_tcpClient->GetPeerInfo();
        QString display;
        if (m_tcpClient->IsReconnectScheduled())
        {
            display = QStringLiteral("⏳ 等待重连…");
        }
        else if (!peer.isEmpty())
        {
            display = peer;
        }
        else
        {
            display = QStringLiteral("未连接");
        }
        m_clientCombo->addItem(display);
    }
    else if (m_activeWorker == m_serial)
    {
        const QString port = m_serial->GetPortName();
        m_clientCombo->addItem(
            port.isEmpty() ? QStringLiteral("未连接") : port);
    }
    else
    {
        m_clientCombo->addItem(QStringLiteral("Active"));
    }

    UpdateReconnectButton();
}

/**
 * @brief 根据当前协议角色与客户端状态更新"断开/重连"按钮文字
 */
void MainWindow::UpdateReconnectButton()
{
    if (m_disconnectClientBtn == nullptr) return;

    if (m_tcpMode && m_tcpPanel != nullptr
        && m_tcpPanel->GetRole() == TcpConfigPanel::Role::Client)
    {
        const bool scheduled = m_tcpClient->IsReconnectScheduled();
        m_disconnectClientBtn->setText(
            scheduled ? QStringLiteral("取消重连") : QStringLiteral("重连"));
    }
    else
    {
        m_disconnectClientBtn->setText(QStringLiteral("断开"));
    }
}

/**
 * @brief Serial 热插拔事件：刷新端口下拉
 */
void MainWindow::SlotSerialPortsChanged(const QStringList& ports)
{
    if (m_serialPanel == nullptr) return;
    m_serialPanel->SetAvailablePorts(ports);
}
