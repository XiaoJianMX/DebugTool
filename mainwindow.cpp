/**
 * @file mainwindow.cpp
 * @brief MainWindow 实现（接入 TCP Server/Client）
 */

#include "mainwindow.h"
#include "core/communicationmanager.h"
#include "core/dataformatter.h"
#include "core/loghandler.h"
#include "protocols/modbusworker.h"
#include "protocols/mqttworker.h"
#include "protocols/serialworker.h"
#include "protocols/tcpclientworker.h"
#include "protocols/tcpserverworker.h"
#include "protocols/udpworker.h"
#include "widgets/components/formrow.h"
#include "widgets/components/statuspill.h"
#include "widgets/components/uifactory.h"
#include "widgets/configpanels/modbusconfigpanel.h"
#include "widgets/configpanels/mqttconfigpanel.h"
#include "widgets/configpanels/serialconfigpanel.h"
#include "widgets/configpanels/tcpconfigpanel.h"
#include "widgets/configpanels/udpconfigpanel.h"
#include "widgets/logdisplay.h"
#include "widgets/theme/responsiveutils.h"
#include "widgets/theme/themedefines.h"
#include "widgets/theme/thememanager.h"

#include <QAction>
#include <QCheckBox>
#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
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
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_commMgr(CommunicationManager::Instance())
    , m_tcpServer(new TcpServerWorker(this))
    , m_tcpClient(new TcpClientWorker(this))
    , m_udp(new UdpWorker(this))
    , m_mqtt(new MqttWorker(this))
    , m_modbus(new ModbusWorker(this))
    , m_serial(new SerialWorker(this))
    , m_loopTimer(new QTimer(this))
{
    setObjectName(QStringLiteral("mainWindow"));
    setWindowTitle(QStringLiteral("调试助手 V1.0.0"));
    setWindowIcon(QIcon(":/icons/debug_tool.png"));
    // qss 根目录：可执行文件同级 qss/ （开发期回退到源码目录）
    {
        const QString appDir = QCoreApplication::applicationDirPath() + QStringLiteral("/qss");
        const QString srcDir = QCoreApplication::applicationDirPath()
                                + QStringLiteral("/../../../qss");
        QDir d(srcDir);
        if (d.exists())
        {
            ThemeManager::Instance()->SetStyleSheetRoot(d.absolutePath());
        }
        else
        {
            ThemeManager::Instance()->SetStyleSheetRoot(appDir);
        }
    }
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
    m_protocolIndex = ProtocolIndex::TcpServer;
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
        ThemeDefines::Space1(), ThemeDefines::Space1(),
        ThemeDefines::Space1(), ThemeDefines::Space1());
    rootLayout->setSpacing(ThemeDefines::Space2());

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

    // 初始宽度按当前屏幕计算
    const int screenW = QGuiApplication::primaryScreen() != nullptr
                            ? QGuiApplication::primaryScreen()->size().width()
                            : ThemeDefines::WindowDefaultWidth();
    const int baseWidth = ResponsiveUtils::LeftPanelWidthFor(screenW);
    // 响应式：保留 min/max 范围，让用户拖拽窗口时宽度按比例伸缩
    widget->setMinimumWidth(qMax(240, baseWidth - 60));
    // widget->setMaximumWidth(qMin(420, baseWidth + 60));
    widget->resize(baseWidth, widget->height());

    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(ThemeDefines::Space2());

    // 协议选择组 stretch=1：当窗体拉高时整列 leftPanel 跟着拉高，
    // 组内各控件(m_configStack / btnRow 等 stretch=0)保持原高度，
    // 多余的留白由 m_configStack 与 btnRow 之间的 vertical spacing 消化。
    // 这样视觉上左侧 Panel 整列从顶到底都是 group 区域，不会出现
    // "协议选择框贴顶、底部一片空"的现象。
    layout->addWidget(BuildNetworkGroup(), 1);

    return widget;
}

QGroupBox* MainWindow::BuildNetworkGroup()
{
    auto* group = UiFactory::CreateGroupBox(QStringLiteral("协议选择"), this);
    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(
        ThemeDefines::Space2(), ThemeDefines::Space2(),
        ThemeDefines::Space2(), ThemeDefines::Space2());
    layout->setSpacing(ThemeDefines::Space1());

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

    // UDP 面板（stack index 1）
    m_udpPanel = new UdpConfigPanel(group);
    m_configStack->addWidget(m_udpPanel);

    // Serial 面板（stack index 2）
    m_serialPanel = new SerialConfigPanel(group);
    m_configStack->addWidget(m_serialPanel);

    // MQTT 面板（stack index 3）
    m_mqttPanel = new MqttConfigPanel(group);
    m_configStack->addWidget(m_mqttPanel);

    // Modbus 面板（stack index 4）
    m_modbusPanel = new ModbusConfigPanel(group);
    m_configStack->addWidget(m_modbusPanel);

    // 注册协议资源到集中表：
    //   key   = ProtocolIndex 枚举值
    //   value = (worker, panel, stackIndex)
    // 后续 SlotProtocolChanged / CollectConfig / RefreshClientTargets /
    // SlotSendClicked 都直接查表，避免重复 if-else。
    m_protocolMap.insert(ProtocolIndex::TcpServer,
        { m_tcpServer, m_tcpPanel, 0 });
    m_protocolMap.insert(ProtocolIndex::TcpClient,
        { m_tcpClient, m_tcpPanel, 0 });
    m_protocolMap.insert(ProtocolIndex::Udp,
        { m_udp,       m_udpPanel,    1 });
    m_protocolMap.insert(ProtocolIndex::Serial,
        { m_serial,    m_serialPanel, 2 });
    m_protocolMap.insert(ProtocolIndex::Mqtt,
        { m_mqtt,      m_mqttPanel,   3 });
    m_protocolMap.insert(ProtocolIndex::Modbus,
        { m_modbus,    m_modbusPanel, 4 });

    // 端点信息查表：worker 指针 -> 取端点字符串的 lambda。
    // 用一张表替代 SlotSendClicked / RefreshClientTargets 里重复的
    // `if (m_activeWorker == m_tcpClient) ... else if (...)` 链。
    // 同时建反向索引 worker -> panel，给 CollectConfig 用。
    m_endpointGetters.insert(m_tcpClient, [this] {
        return m_tcpClient->GetPeerInfo();
    });
    m_endpointGetters.insert(m_udp, [this] {
        return m_udp->GetRemoteInfo();
    });
    m_endpointGetters.insert(m_mqtt, [this] {
        return m_mqtt->GetBrokerInfo();
    });
    m_endpointGetters.insert(m_modbus, [this] {
        return m_modbus->GetEndpointInfo();
    });
    m_endpointGetters.insert(m_serial, [this] {
        const QString p = m_serial->GetPortName();
        return p.isEmpty() ? QStringLiteral("Serial") : p;
    });
    // m_tcpServer 端点用"所有客户端"作为发送日志的兜底显示
    m_endpointGetters.insert(m_tcpServer, [] {
        return QStringLiteral("所有客户端");
    });

    // 目标下拉填充动作表：每种 worker 自行决定 m_clientCombo 里要显示什么。
    // 代替 RefreshClientTargets 里 6 个分支的 if-else 链。
    m_comboFillers.insert(m_tcpServer, [this] {
        m_clientCombo->addItem(QStringLiteral("所有客户端"));
        m_clientCombo->addItems(m_tcpServer->GetClientList());
    });
    m_comboFillers.insert(m_tcpClient, [this] {
        if (m_tcpClient->IsReconnectScheduled())
        {
            m_clientCombo->addItem(QStringLiteral("⏳ 等待重连…"));
            return;
        }
        const QString peer = m_tcpClient->GetPeerInfo();
        m_clientCombo->addItem(peer.isEmpty() ? QStringLiteral("未连接") : peer);
    });
    m_comboFillers.insert(m_udp, [this] {
        const QString remote = m_udp->GetRemoteInfo();
        m_clientCombo->addItem(remote.isEmpty() ? QStringLiteral("未绑定") : remote);
    });
    m_comboFillers.insert(m_mqtt, [this] {
        m_clientCombo->addItem(m_mqtt->GetBrokerInfo());
    });
    m_comboFillers.insert(m_modbus, [this] {
        m_clientCombo->addItem(m_modbus->GetEndpointInfo());
    });
    m_comboFillers.insert(m_serial, [this] {
        const QString port = m_serial->GetPortName();
        m_clientCombo->addItem(port.isEmpty() ? QStringLiteral("未连接") : port);
    });

    // 反向索引：worker -> panel，给 CollectConfig 用
    m_workerToPanel.insert(m_tcpServer, m_tcpPanel);
    m_workerToPanel.insert(m_tcpClient, m_tcpPanel);
    m_workerToPanel.insert(m_udp,       m_udpPanel);
    m_workerToPanel.insert(m_mqtt,      m_mqttPanel);
    m_workerToPanel.insert(m_modbus,    m_modbusPanel);
    m_workerToPanel.insert(m_serial,    m_serialPanel);

    layout->addWidget(m_configStack, 0);

    auto* btnRow = new QHBoxLayout;
    btnRow->setSpacing(ThemeDefines::Space2());
    m_openBtn = UiFactory::CreateButton(QStringLiteral("打开"), group,
                                        UiFactory::ButtonVariant::Primary,
                                        ThemeDefines::Size::Lg);
    m_closeBtn = UiFactory::CreateButton(QStringLiteral("关闭"), group,
                                         UiFactory::ButtonVariant::Default,
                                         ThemeDefines::Size::Lg);
    m_closeBtn->setEnabled(false);
    // 与右侧协议下拉视觉对齐，按钮占满剩余空间
    m_openBtn->setMinimumWidth(120);
    m_openBtn->setMinimumHeight(80);
    m_closeBtn->setMinimumWidth(120);
    m_closeBtn->setMinimumHeight(80);
    QFont openFont = m_openBtn->font();
    openFont.setPointSize(ThemeDefines::FontSizeH1());
    m_openBtn->setFont(openFont);
    QFont closeFont = m_closeBtn->font();
    closeFont.setPointSize(ThemeDefines::FontSizeH1());
    m_closeBtn->setFont(closeFont);
    btnRow->addWidget(m_openBtn, 1);
    btnRow->addWidget(m_closeBtn, 1);
    layout->addLayout(btnRow);

    return group;
}

QGroupBox* MainWindow::BuildReceiveGroup()
{
    auto* group = UiFactory::CreateGroupBox(QStringLiteral("接收"), this);
    group->setObjectName(QStringLiteral("recvGroup"));
    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(
        ThemeDefines::Space1(), ThemeDefines::Space2(),
        ThemeDefines::Space1(), ThemeDefines::Space1());
    layout->setSpacing(ThemeDefines::Space1());

    // 单行：模式 + 两个开关
    auto* row = new QHBoxLayout;
    row->setSpacing(ThemeDefines::Space2());
    m_recvAsciiRadio = UiFactory::CreateRadioButton(QStringLiteral("ASCII"), group);
    m_recvHexRadio = UiFactory::CreateRadioButton(QStringLiteral("HEX"), group);
    m_recvAsciiRadio->setChecked(true);
    row->addWidget(m_recvAsciiRadio);
    row->addWidget(m_recvHexRadio);
    row->addSpacing(ThemeDefines::Space2());
    m_logModeCheck = UiFactory::CreateCheckBox(QStringLiteral("日志模式"), group);
    m_autoWrapCheck = UiFactory::CreateCheckBox(QStringLiteral("自动换行"), group);
    row->addWidget(m_logModeCheck);
    row->addWidget(m_autoWrapCheck);
    row->addStretch();
    layout->addLayout(row);

    return group;
}

QGroupBox* MainWindow::BuildSendGroup()
{
    auto* group = UiFactory::CreateGroupBox(QStringLiteral("发送"), this);
    group->setObjectName(QStringLiteral("sendGroup"));
    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(
        ThemeDefines::Space1(), ThemeDefines::Space2(),
        ThemeDefines::Space1(), ThemeDefines::Space1());
    layout->setSpacing(ThemeDefines::Space1());

    // 单行：模式 + 解析转义 + 循环发送 + 循环间隔
    auto* row = new QHBoxLayout;
    row->setSpacing(ThemeDefines::Space2());
    m_sendAsciiRadio = UiFactory::CreateRadioButton(QStringLiteral("ASCII"), group);
    m_sendHexRadio = UiFactory::CreateRadioButton(QStringLiteral("HEX"), group);
    m_sendAsciiRadio->setChecked(true);
    row->addWidget(m_sendAsciiRadio);
    row->addWidget(m_sendHexRadio);
    row->addSpacing(ThemeDefines::Space2());
    auto* escapeCheck = UiFactory::CreateCheckBox(QStringLiteral("解析转义"), group);
    m_loopCheck = UiFactory::CreateCheckBox(QStringLiteral("循环发送"), group);
    row->addWidget(escapeCheck);
    row->addWidget(m_loopCheck);
    // 循环时间间隔：标签 + spinBox (ms)，紧贴循环发送复选框
    auto* intervalLabel = UiFactory::CreateLabel(QStringLiteral("间隔"), group);
    intervalLabel->setProperty("role", QStringLiteral("caption"));
    row->addWidget(intervalLabel);
    m_loopIntervalSpin = UiFactory::CreateSpinBox(group);
    m_loopIntervalSpin->setRange(50, 60000);   // 50ms ~ 60s
    m_loopIntervalSpin->setSingleStep(100);
    m_loopIntervalSpin->setValue(1000);         // 默认 1s
    m_loopIntervalSpin->setSuffix(QStringLiteral(" ms"));
    m_loopIntervalSpin->setMinimumWidth(96);
    row->addWidget(m_loopIntervalSpin);
    row->addStretch();
    layout->addLayout(row);

    return group;
}

QWidget* MainWindow::BuildRightPanel()
{
    auto* widget = new QWidget(this);
    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(ThemeDefines::Space1());

    m_logDisplay = new LogDisplay(widget);
    layout->addWidget(m_logDisplay, 1);

    // 接收 / 发送设置：横向并排放在目标行之上
    auto* rxTxRow = new QHBoxLayout;
    rxTxRow->setSpacing(ThemeDefines::Space1());
    rxTxRow->addWidget(BuildReceiveGroup(), 1);
    rxTxRow->addWidget(BuildSendGroup(), 1);
    layout->addLayout(rxTxRow);

    // 目标选择 + 断开指定客户端
    auto* sendBar = new QHBoxLayout;
    sendBar->setSpacing(ThemeDefines::Space2());
    sendBar->addWidget(UiFactory::CreateLabel(QStringLiteral("目标:"), widget));
    m_clientCombo = UiFactory::CreateComboBox(widget);
    m_clientCombo->setEditable(false);
    // 文本过长时使用省略号，而不是按最大字符截断
    m_clientCombo->setSizeAdjustPolicy(
        QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_clientCombo->setMinimumContentsLength(8);
    m_clientCombo->setMinimumWidth(120);
    m_clientCombo->addItem(QStringLiteral("所有客户端"));
    sendBar->addWidget(m_clientCombo, 1);
    m_disconnectClientBtn = UiFactory::CreateButton(QStringLiteral("断开"), widget,
                                                    UiFactory::ButtonVariant::Danger,
                                                    ThemeDefines::Size::Sm);
    sendBar->addWidget(m_disconnectClientBtn);
    sendBar->addStretch();
    layout->addLayout(sendBar);

    auto* editRow = new QHBoxLayout;
    editRow->setSpacing(ThemeDefines::Space2());
    m_sendEdit = UiFactory::CreatePlainTextEdit(QStringLiteral("在此输入要发送的内容..."), widget);
    // 发送编辑框默认高度（约 3 行），可继续扩展
    m_sendEdit->setFixedHeight(ThemeDefines::ControlHeightLg() * 3);
    m_sendEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    editRow->addWidget(m_sendEdit, 1);
    m_sendBtn = UiFactory::CreateButton(QStringLiteral("发送"), widget,
                                        UiFactory::ButtonVariant::Primary,
                                        ThemeDefines::Size::Lg);
    // 按钮高度与编辑框保持一致（3 倍 Lg = 84px），覆盖 QSS 默认值
    m_sendBtn->setMinimumHeight(ThemeDefines::ControlHeightLg() * 3);
    m_sendBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // 文字字号放大，按钮变大时与编辑框视觉协调
    QFont btnFont = m_sendBtn->font();
    btnFont.setPointSize(ThemeDefines::FontSizeH1());
    m_sendBtn->setFont(btnFont);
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
    connect(m_logDisplay, &LogDisplay::SigSaveClicked, this, &MainWindow::SlotSaveClicked);

    // 循环发送：复选框 → 启停 timer；时间间隔 spin → 更新 timer interval；
    // timer 到点 → 调一次发送逻辑。
    if (m_loopCheck != nullptr)
    {
        connect(m_loopCheck, &QCheckBox::toggled,
                this, &MainWindow::SlotLoopCheckToggled);
    }
    if (m_loopIntervalSpin != nullptr)
    {
        connect(m_loopIntervalSpin, qOverload<int>(&QSpinBox::valueChanged),
                this, &MainWindow::SlotLoopIntervalChanged);
    }
    if (m_loopTimer != nullptr)
    {
        connect(m_loopTimer, &QTimer::timeout,
                this, &MainWindow::SlotLoopTimerTimeout);
    }

    // 发送模式(ASCII/HEX)切换：把发送框内已有内容按新模式重新格式化
    // 注意：必须用 clicked 而非 toggled。QButtonGroup 排他切换时，旧 radio
    // 也会发 toggled(false)，从而 slot 会被连续触发两次、把同一段文本
    // 转换两次。clicked 只在用户主动点击时 emit，且每次只 emit 被点中的
    // 那个，行为唯一。
    connect(m_sendAsciiRadio, &QRadioButton::clicked,
            this, &MainWindow::SlotSendModeChanged);
    connect(m_sendHexRadio, &QRadioButton::clicked,
            this, &MainWindow::SlotSendModeChanged);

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
    m_protocolIndex = index;
    m_tcpMode = (index == ProtocolIndex::TcpServer || index == ProtocolIndex::TcpClient);

    // 切换协议时主动停掉循环发送，避免后台 timer 用旧 worker 继续触发
    if (m_loopTimer != nullptr && m_loopTimer->isActive())
    {
        m_loopTimer->stop();
    }
    if (m_loopCheck != nullptr && m_loopCheck->isChecked())
    {
        m_loopCheck->setChecked(false);
    }

    // 1) 切换前先关闭上一个 worker，避免后台仍处于连接 / 收发状态
    if (m_activeWorker != nullptr
        && m_activeWorker->GetState() != ICommunication::State::Disconnected)
    {
        m_activeWorker->Close();
        LogHandler::Instance()->Log(
            QStringLiteral("已自动关闭：%1").arg(m_activeWorker->GetTypeName()));
    }

    // 2) 查表得到目标 (worker, panel, stackIndex)
    const auto it = m_protocolMap.constFind(index);
    if (it == m_protocolMap.constEnd())
    {
        // 未知协议：清空激活态
        m_activeWorker = nullptr;
        m_commMgr->SetActiveWorker(nullptr);
        m_openBtn->setEnabled(true);
        m_closeBtn->setEnabled(false);
        m_statusPill->SetKind(StatusPill::Kind::Neutral);
        m_statusPill->SetText(QStringLiteral("● 就绪"));
        RefreshClientTargets();
        return;
    }
    const ProtocolEntry& entry = it.value();
    m_configStack->setCurrentIndex(entry.stackIndex);
    m_activeWorker = entry.worker;

    // 3) TCP 角色切换：Server/Client 共用面板，由 index 决定显示形态
    if (index == ProtocolIndex::TcpServer && m_tcpPanel != nullptr)
    {
        m_tcpPanel->SetRole(TcpConfigPanel::Role::Server);
    }
    else if (index == ProtocolIndex::TcpClient && m_tcpPanel != nullptr)
    {
        m_tcpPanel->SetRole(TcpConfigPanel::Role::Client);
    }

    // 4) 切到串口时主动刷一次端口列表（沿用旧行为）
    if (index == ProtocolIndex::Serial && m_serialPanel != nullptr)
    {
        m_serialPanel->RefreshPorts();
    }

    // 5) 重新挂到 CommunicationManager
    m_commMgr->SetActiveWorker(m_activeWorker);

    // 6) 切换后强制让 UI 处于"未连接"状态：
    //    打开按钮可用，关闭按钮禁用（必须由用户重新点"打开"才能用新协议）
    m_openBtn->setEnabled(true);
    m_closeBtn->setEnabled(false);
    m_statusPill->SetKind(StatusPill::Kind::Neutral);
    m_statusPill->SetText(QStringLiteral("● 就绪"));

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
        //通知内部panel组件进行UI失能和使能
        const ProtocolEntry entry = m_protocolMap.value(m_protocolIndex);
        if(entry.panel != nullptr)
        {
            NotifyPanelComponentEnable(entry.panel,false);
        }
    }
}

/**
 * @brief 关闭
 */
void MainWindow::HandleClose()
{
    // 关闭连接时主动停掉循环发送，避免后台 timer 继续触发
    if (m_loopTimer != nullptr && m_loopTimer->isActive())
    {
        m_loopTimer->stop();
    }
    if (m_loopCheck != nullptr && m_loopCheck->isChecked())
    {
        m_loopCheck->setChecked(false);
    }
    m_commMgr->CloseCurrent();
    m_openBtn->setEnabled(true);
    m_closeBtn->setEnabled(false);
    RefreshClientTargets();
    const ProtocolEntry entry = m_protocolMap.value(m_protocolIndex);
    if(entry.panel != nullptr)
    {
        NotifyPanelComponentEnable(entry.panel,true);
    }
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
    if(m_activeWorker->GetState() == ICommunication::State::Disconnected ||
        m_activeWorker->GetState() == ICommunication::State::Connecting ||
        m_activeWorker->GetState() == ICommunication::State::Error)
    {
        LogHandler::Instance()->Log(QStringLiteral("未连接会出现未知错误"), LogHandler::LogLevel::Error);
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
        if(m_tcpServer->GetClientList().isEmpty())
        {
            LogHandler::Instance()->Log(
                QStringLiteral("当前未有客户端链接"), LogHandler::LogLevel::Error);
            return;
        }
        const int idx = m_clientCombo->currentIndex();
        // 发送模式 radio 控制发送日志格式：HEX→hex 字符串，ASCII→UTF-8 字符串
        const bool hexMode = m_sendHexRadio != nullptr && m_sendHexRadio->isChecked();
        if (idx <= 0)
        {
            m_tcpServer->SendData(data);
            m_logDisplay->AppendSend(
                DataFormatter::FormatSendLog(data, QStringLiteral("ALL"), hexMode));
        }
        else
        {
            const QString id = m_clientCombo->currentText();
            const bool ok = m_tcpServer->SendToClient(id, data);
            if (ok)
            {
                m_logDisplay->AppendSend(
                    DataFormatter::FormatSendLog(data, id, hexMode));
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
        // 端点描述：查表替代原先的 if (m_activeWorker == m_xxx) 链
        const QString peer = CurrentEndpoint();
        // 发送模式 radio 控制发送日志格式：HEX→hex 字符串，ASCII→UTF-8 字符串
        const bool hexMode = m_sendHexRadio != nullptr && m_sendHexRadio->isChecked();
        m_logDisplay->AppendSend(
            DataFormatter::FormatSendLog(data, peer, hexMode));
    }
}

/**
 * @brief 循环发送复选框状态变化
 *
 * - 勾选：启动 timer 立即发一次，随后按 spinBox 间隔循环。
 * - 取消：停止 timer。
 *
 * 切换协议 / 关闭连接时，HandleClose / SlotProtocolChanged 会主动调
 * SetLoopEnabled(false) 兜底，避免后台 timer 继续触发发送。
 */
void MainWindow::SlotLoopCheckToggled(bool checked)
{
    if (m_loopTimer == nullptr) return;
    if (checked)
    {
        // 同步一次间隔（防止 spinBox 之后才更新）
        SlotLoopIntervalChanged(m_loopIntervalSpin != nullptr
                                    ? m_loopIntervalSpin->value()
                                    : 1000);
        // 立即发一帧，然后按 interval 循环
        SlotSendClicked();
        m_loopTimer->start();
        LogHandler::Instance()->Log(
            QStringLiteral("循环发送已启动（间隔 %1 ms）")
                .arg(m_loopIntervalSpin != nullptr
                         ? m_loopIntervalSpin->value()
                         : 1000));
    }
    else
    {
        if (m_loopTimer->isActive())
        {
            m_loopTimer->stop();
            LogHandler::Instance()->Log(QStringLiteral("循环发送已停止"));
        }
    }
}

/**
 * @brief 循环时间间隔变化：实时更新 timer 的 interval
 *
 * 即使用户在循环运行中改间隔，也立即生效（timer 重新计时按新值）。
 */
void MainWindow::SlotLoopIntervalChanged(int valueMs)
{
    if (m_loopTimer == nullptr) return;
    m_loopTimer->setInterval(qMax(50, valueMs));
}

/**
 * @brief 循环发送 timer 到点：调用一次发送
 *
 * 若发送框内容为空、或当前未连接，发送会直接 return（不报错），
 * 但日志会被刷屏。这里主动停掉 timer，避免空转。
 */
void MainWindow::SlotLoopTimerTimeout()
{
    if (m_sendEdit == nullptr) return;
    if (m_sendEdit->toPlainText().isEmpty())
    {
        if (m_loopTimer != nullptr && m_loopTimer->isActive())
        {
            m_loopTimer->stop();
        }
        if (m_loopCheck != nullptr)
        {
            m_loopCheck->setChecked(false);
        }
        LogHandler::Instance()->Log(QStringLiteral("发送内容为空，已停止循环发送"),
                                    LogHandler::LogLevel::Warning);
        return;
    }
    SlotSendClicked();
}

void MainWindow::SlotClearClicked()
{
    m_logDisplay->ClearAll();
    m_commMgr->ResetCounter();
}

/**
 * @brief 保存当前日志区全部内容到文件
 *
 * - 默认目录：用户文档目录（跨平台：Windows/macOS/Linux 都是可写位置）
 * - 默认文件名：debug_log_20260628_210000.txt
 * - 过滤器：文本文件 (*.txt) / 日志文件 (*.log) / 所有文件 (*)
 * - 编码：UTF-8，与日志区显示一致
 *
 * 写入成功/失败/取消都通过 LogHandler 给出系统提示。
 */
void MainWindow::SlotSaveClicked()
{
    if (m_logDisplay == nullptr) return;

    const QString text = m_logDisplay->GetLogText();
    if (text.isEmpty())
    {
        LogHandler::Instance()->Log(QStringLiteral("日志为空，未保存"),
                                    LogHandler::LogLevel::Warning);
        return;
    }

    // 默认文件名：debug_log_yyyyMMdd_HHmmss
    const QString stamp = QDateTime::currentDateTime()
                              .toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString defaultName = QStringLiteral("debug_log_%1.txt").arg(stamp);

    // 默认目录：文档目录；不可用时回退到 home
    QString defaultDir = QDir::homePath() + QStringLiteral("/Documents");
    if (!QDir(defaultDir).exists())
    {
        defaultDir = QDir::homePath();
    }

    const QString selectedPath = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("保存日志"),
        QDir(defaultDir).filePath(defaultName),
        QStringLiteral("文本文件 (*.txt);;日志文件 (*.log);;所有文件 (*)"));
    if (selectedPath.isEmpty())
    {
        // 用户取消：安静返回，不弹错误
        return;
    }

    QFile file(selectedPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
    {
        LogHandler::Instance()->Log(
            QStringLiteral("无法打开文件：%1 (%2)").arg(selectedPath, file.errorString()),
            LogHandler::LogLevel::Error);
        return;
    }

    const QByteArray bytes = text.toUtf8();
    const qint64 written = file.write(bytes);
    file.close();

    if (written != bytes.size())
    {
        LogHandler::Instance()->Log(
            QStringLiteral("写入文件失败：%1").arg(selectedPath),
            LogHandler::LogLevel::Error);
        return;
    }

    LogHandler::Instance()->Log(
        QStringLiteral("日志已保存到：%1 (%2 字节)").arg(selectedPath).arg(written));
}

void MainWindow::SlotDataReceived(const QByteArray& data, const QString& fromInfo)
{
    // 接收模式 radio 控制日志格式：HEX→hex 字符串，ASCII→UTF-8 字符串
    const bool hexMode = m_recvHexRadio != nullptr && m_recvHexRadio->isChecked();
    m_logDisplay->AppendRecv(DataFormatter::FormatReceiveLog(data, fromInfo, hexMode));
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

/**
 * @brief 发送模式切换时，把发送框中的内容按新模式重新格式化显示
 *
 * - ASCII → HEX: 当前文本视为 UTF-8 字符串，转换为 "31 32 33 ..." 形式
 * - HEX   → ASCII: 当前文本视为 HEX 串（"313233" / "31 32 33"），解码为字节
 *                 再以 UTF-8 还原为字符串
 *
 * 切换瞬间（slot 触发时）m_sendHexRadio 已是新状态：m_sendHexRadio->isChecked()
 * 为真 → 进入 HEX 模式；否则为 ASCII 模式。空文本或 HEX 格式错误时跳过。
 */
void MainWindow::SlotSendModeChanged()
{
    if (m_sendEdit == nullptr) return;

    const QString text = m_sendEdit->toPlainText();
    if (text.isEmpty())
    {
        LogHandler::Instance()->Log(QStringLiteral("发送内容为空"));
        return;
    }

    const bool toHex = m_sendHexRadio->isChecked();

    if (toHex)
    {
        // ASCII → HEX：把文本按 UTF-8 展开成 hex 字符串
        QByteArray raw = text.toUtf8().toHex(' ');
        m_sendEdit->setPlainText(QString(raw).toUpper());
        QTextCursor c = m_sendEdit->textCursor();
        c.movePosition(QTextCursor::Start);
        m_sendEdit->setTextCursor(c);
    }
    else
    {
        // HEX → ASCII：解析失败（奇数长度 / 非 hex 字符）则保留原文并提示
        const QByteArray bytes = DataFormatter::HexToBytes(text);
        if (bytes.isEmpty())
        {
            // 区分"输入框是空 hex"和"格式非法"
            const QString stripped = text;
            bool allHexOrSpace = true;
            for (QChar ch : stripped)
            {
                if (ch.isSpace()) continue;
                if (!((ch >= '0' && ch <= '9')
                      || (ch >= 'a' && ch <= 'f')
                      || (ch >= 'A' && ch <= 'F')))
                {
                    allHexOrSpace = false;
                    break;
                }
            }
            if (!allHexOrSpace || (stripped.size() % 2) != 0)
            {
                LogHandler::Instance()->Log(
                    QStringLiteral("HEX 内容格式错误，无法转换为 ASCII"),
                    LogHandler::LogLevel::Warning);
                return;
            }
            // 长度合法但 HexToBytes 返回空：极少发生，保持原样
            return;
        }
        m_sendEdit->setPlainText(QString::fromUtf8(bytes));
        QTextCursor c = m_sendEdit->textCursor();
        c.movePosition(QTextCursor::Start);
        m_sendEdit->setTextCursor(c);
    }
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
/**
 * @brief 把当前协议面板的配置收集为 QVariantMap
 */
QVariantMap MainWindow::CollectConfig() const
{
    if (m_activeWorker == nullptr) return QVariantMap();
    // 查 m_workerToPanel 反向索引，代替原先 4 个 if (m_activeWorker == m_xxx) 链
    const auto it = m_workerToPanel.constFind(m_activeWorker);
    if (it == m_workerToPanel.constEnd() || it.value() == nullptr)
    {
        return QVariantMap();
    }
    return it.value()->GetConfig();
}

/**
 * @brief 刷新目标客户端下拉
 * - TCP Server：所有已连接 client + "所有客户端"
 * - TCP Client：远端地址:端口
 * - UDP：默认远端
 * - Serial：当前端口名
 * - 其他：单一项 "Active"
 */
QString MainWindow::CurrentEndpoint(const QString& fallback) const
{
    if (m_activeWorker == nullptr) return fallback;
    const auto it = m_endpointGetters.constFind(m_activeWorker);
    if (it == m_endpointGetters.constEnd()) return fallback;
    return it.value()();
}

void MainWindow::RefreshClientTargets()
{
    m_clientCombo->clear();

    if (m_activeWorker == nullptr)
    {
        m_clientCombo->addItem(QStringLiteral("未连接"));
        UpdateReconnectButton();
        return;
    }

    // 查表：每种 worker 自行决定 m_clientCombo 里要显示什么。
    // 查不到时兜底为 "Active"。
    const auto it = m_comboFillers.constFind(m_activeWorker);
    if (it != m_comboFillers.constEnd())
    {
        it.value()();
    }
    else
    {
        m_clientCombo->addItem(QStringLiteral("Active"));
    }

    UpdateReconnectButton();
}

/**
 * @brief 窗口尺寸变化：重新评估左栏基准宽度（响应式断点）
 */
void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    UpdateLeftPanelForTier();
}

/**
 * @brief 重新评估左栏宽度
 *
 * 根据窗口当前宽度所属断点，调整左侧 panel 的 min/max 区间。
 * 实际宽度由用户在 min/max 之间自由调整（已不是 fixedWidth）。
 */
void MainWindow::UpdateLeftPanelForTier()
{
    QWidget* leftPanel = findChild<QWidget*>(QStringLiteral("leftPanel"));
    if (leftPanel == nullptr) return;

    const int w = this->width();
    const int baseWidth = ResponsiveUtils::LeftPanelWidthFor(w);
    leftPanel->setMinimumWidth(qMax(240, baseWidth - 60));
    leftPanel->setMaximumWidth(qMin(420, baseWidth + 60));
}

void MainWindow::NotifyPanelComponentEnable(IConfigPanel *panel, bool enable)
{
    panel->SetComponentEnable(enable);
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
