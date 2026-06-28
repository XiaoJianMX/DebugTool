/**
 * @file mainwindow.cpp
 * @brief MainWindow 实现
 */

#include "mainwindow.h"
#include "core/communicationmanager.h"
#include "core/dataformatter.h"
#include "core/loghandler.h"
#include "widgets/logdisplay.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

/**
 * @brief 构造主窗口：构建 UI + 状态栏 + 绑定信号槽
 */
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_commMgr(CommunicationManager::Instance())
{
    setWindowTitle(QStringLiteral("网络调试助手 V1.0.0"));
    resize(1100, 720);

    BuildUi();
    BuildStatusBar();
    ConnectSignals();

    LogHandler::Instance()->Log(QStringLiteral("调试助手已启动"));
    m_commMgr->ResetCounter();
}

/**
 * @brief 析构
 */
MainWindow::~MainWindow()
{
}

/**
 * @brief 构建中央窗口（左右分栏）
 */
void MainWindow::BuildUi()
{
    auto* central = new QWidget(this);
    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(6, 6, 6, 6);
    rootLayout->setSpacing(6);

    rootLayout->addWidget(BuildLeftPanel(), 0);
    rootLayout->addWidget(BuildRightPanel(), 1);

    setCentralWidget(central);
}

/**
 * @brief 构建左侧配置面板（网络 + 接收 + 发送 三段）
 */
QWidget* MainWindow::BuildLeftPanel()
{
    auto* widget = new QWidget(this);
    widget->setFixedWidth(320);
    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(8);

    layout->addWidget(BuildNetworkGroup());
    layout->addWidget(BuildReceiveGroup());
    layout->addWidget(BuildSendGroup());
    layout->addStretch();

    return widget;
}

/**
 * @brief 构建"网络设置"分组
 *
 * 协议下拉 + QStackedWidget（每个协议一个占位页）+ 打开/关闭按钮。
 * 占位页将在阶段二/三/四 替换为真正的协议配置面板。
 */
QGroupBox* MainWindow::BuildNetworkGroup()
{
    auto* group = new QGroupBox(QStringLiteral("网络设置"), this);
    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(8, 12, 8, 8);
    layout->setSpacing(6);

    auto* protocolRow = new QHBoxLayout;
    protocolRow->addWidget(new QLabel(QStringLiteral("协议类型："), group));
    m_protocolCombo = new QComboBox(group);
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

    // 配置栈：先放 6 个占位 Label，后续阶段替换
    m_configStack = new QStackedWidget(group);
    for (int i = 0; i < 6; ++i)
    {
        auto* placeholder = new QLabel(
            QStringLiteral("【%1 配置面板】阶段二/三/四 完善").arg(m_protocolCombo->itemText(i)),
            group);
        placeholder->setAlignment(Qt::AlignCenter);
        placeholder->setMinimumHeight(140);
        placeholder->setStyleSheet(QStringLiteral("QLabel{background:#f4f4f4;border:1px solid #ccc;color:#666;}"));
        m_configStack->addWidget(placeholder);
    }
    layout->addWidget(m_configStack);

    auto* btnRow = new QHBoxLayout;
    m_openBtn = new QPushButton(QStringLiteral("打开"), group);
    m_closeBtn = new QPushButton(QStringLiteral("关闭"), group);
    m_closeBtn->setEnabled(false);
    btnRow->addWidget(m_openBtn);
    btnRow->addWidget(m_closeBtn);
    layout->addLayout(btnRow);

    return group;
}

/**
 * @brief 构建"接收设置"分组（ASCII/HEX + 日志模式 + 自动换行）
 */
QGroupBox* MainWindow::BuildReceiveGroup()
{
    auto* group = new QGroupBox(QStringLiteral("接收设置"), this);
    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(8, 12, 8, 8);
    layout->setSpacing(6);

    auto* modeRow = new QHBoxLayout;
    m_recvAsciiRadio = new QRadioButton(QStringLiteral("ASCII"), group);
    m_recvHexRadio = new QRadioButton(QStringLiteral("HEX"), group);
    m_recvAsciiRadio->setChecked(true);
    modeRow->addWidget(m_recvAsciiRadio);
    modeRow->addWidget(m_recvHexRadio);
    modeRow->addStretch();
    layout->addLayout(modeRow);

    m_logModeCheck = new QCheckBox(QStringLiteral("日志模式"), group);
    m_autoWrapCheck = new QCheckBox(QStringLiteral("自动换行"), group);
    layout->addWidget(m_logModeCheck);
    layout->addWidget(m_autoWrapCheck);

    return group;
}

/**
 * @brief 构建"发送设置"分组（ASCII/HEX + 转义/循环 + 快捷指令/历史）
 */
QGroupBox* MainWindow::BuildSendGroup()
{
    auto* group = new QGroupBox(QStringLiteral("发送设置"), this);
    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(8, 12, 8, 8);
    layout->setSpacing(6);

    auto* modeRow = new QHBoxLayout;
    m_sendAsciiRadio = new QRadioButton(QStringLiteral("ASCII"), group);
    m_sendHexRadio = new QRadioButton(QStringLiteral("HEX"), group);
    m_sendAsciiRadio->setChecked(true);
    modeRow->addWidget(m_sendAsciiRadio);
    modeRow->addWidget(m_sendHexRadio);
    modeRow->addStretch();
    layout->addLayout(modeRow);

    auto* escapeCheck = new QCheckBox(QStringLiteral("解析转义字符"), group);
    auto* loopCheck = new QCheckBox(QStringLiteral("循环发送"), group);
    layout->addWidget(escapeCheck);
    layout->addWidget(loopCheck);

    auto* shortcutRow = new QHBoxLayout;
    auto* shortcutBtn = new QPushButton(QStringLiteral("快捷指令"), group);
    auto* historyBtn = new QPushButton(QStringLiteral("历史记录"), group);
    shortcutRow->addWidget(shortcutBtn);
    shortcutRow->addWidget(historyBtn);
    layout->addLayout(shortcutRow);

    return group;
}

/**
 * @brief 构建右侧主区（标题 + LogDisplay + 目标选择 + 发送框）
 */
QWidget* MainWindow::BuildRightPanel()
{
    auto* widget = new QWidget(this);
    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(6);

    auto* titleBar = new QHBoxLayout;
    auto* titleLabel = new QLabel(QStringLiteral("数据日志  V1.0.0"), widget);
    auto font = titleLabel->font();
    font.setBold(true);
    titleLabel->setFont(font);
    titleBar->addWidget(titleLabel);
    titleBar->addStretch();
    layout->addLayout(titleBar);

    m_logDisplay = new LogDisplay(widget);
    layout->addWidget(m_logDisplay, 1);

    auto* sendBar = new QHBoxLayout;
    sendBar->addWidget(new QLabel(QStringLiteral("目标:"), widget));
    m_clientCombo = new QComboBox(widget);
    m_clientCombo->setEditable(false);
    m_clientCombo->addItem(QStringLiteral("所有客户端"));
    sendBar->addWidget(m_clientCombo);
    auto* disconnectBtn = new QPushButton(QStringLiteral("断开"), (widget));
    sendBar->addWidget(disconnectBtn);
    layout->addLayout(sendBar);

    auto* editRow = new QHBoxLayout;
    m_sendEdit = new QPlainTextEdit(widget);
    m_sendEdit->setMaximumHeight(80);
    m_sendEdit->setPlaceholderText(QStringLiteral("在此输入要发送的内容..."));
    editRow->addWidget(m_sendEdit, 1);
    m_sendBtn = new QPushButton(QStringLiteral("发送"), widget);
    m_sendBtn->setFixedWidth(80);
    editRow->addWidget(m_sendBtn);
    layout->addLayout(editRow);

    return widget;
}

/**
 * @brief 辅助：返回一个新 QWidget 指针（用于 QPushButton 的 parent）
 *
 * 仅 BuildRightPanel 内部使用，避免出现"未声明的 group_unused"误用。
 */
static QWidget* group_unused(QWidget* parent)
{
    return parent;
}

/**
 * @brief 构建状态栏：左侧状态文字，右侧永久部件 RX/TX
 */
void MainWindow::BuildStatusBar()
{
    m_statusLabel = new QLabel(QStringLiteral("就绪"), this);
    m_rxLabel = new QLabel(QStringLiteral("RX: 0"), this);
    m_txLabel = new QLabel(QStringLiteral("TX: 0"), this);
    m_rxLabel->setMinimumWidth(100);
    m_txLabel->setMinimumWidth(100);

    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_rxLabel);
    statusBar()->addPermanentWidget(m_txLabel);
}

/**
 * @brief 绑定所有信号槽
 *
 * - 协议切换 / 打开 / 关闭 / 发送 / 清除 → 本类槽
 * - 通信管理器 4 个事件 → 本类对应槽
 * - LogHandler 系统日志 → 匿名 lambda 写入日志面板
 */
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

    // 系统日志统一写入 LogDisplay 的系统色通道
    connect(LogHandler::Instance(), &LogHandler::SigLogAppended, this,
            [this](const QString& text, int /*level*/) {
                m_logDisplay->AppendSystem(text);
            });
}

/**
 * @brief 统一日志追加入口
 */
void MainWindow::AppendLog(const QString& text, const QColor& color)
{
    m_logDisplay->AppendText(text, color);
}

/**
 * @brief 协议下拉切换 → 切换 StackWidget 当前页 + 系统日志
 */
void MainWindow::SlotProtocolChanged(int index)
{
    if (m_configStack != nullptr)
    {
        m_configStack->setCurrentIndex(index);
    }
    LogHandler::Instance()->Log(
        QStringLiteral("切换协议：%1").arg(m_protocolCombo->currentText()));
}

/**
 * @brief 打开按钮：使用占位配置调用 Manager 打开
 *
 * 当前阶段协议 Worker 尚未接入，调用会触发"未选择有效通信实例"错误，
 * 这是预期的——阶段二起会被各协议的 Open 替代。
 */
void MainWindow::SlotOpenClicked()
{
    QVariantMap config;
    config.insert(QStringLiteral("port"), 8888);
    config.insert(QStringLiteral("address"), QStringLiteral("0.0.0.0"));

    if (m_commMgr->OpenCurrent(config))
    {
        m_openBtn->setEnabled(false);
        m_closeBtn->setEnabled(true);
    }
}

/**
 * @brief 关闭按钮：关闭并重置按钮状态
 */
void MainWindow::SlotCloseClicked()
{
    m_commMgr->CloseCurrent();
    m_openBtn->setEnabled(true);
    m_closeBtn->setEnabled(false);
}

/**
 * @brief 发送按钮：根据 ASCII/HEX 单选解析输入并发送
 */
void MainWindow::SlotSendClicked()
{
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

    m_commMgr->Send(data);
    m_logDisplay->AppendSend(DataFormatter::FormatSendLog(data, QStringLiteral("Active"), false));
}

/**
 * @brief 清除日志并重置收发计数
 */
void MainWindow::SlotClearClicked()
{
    m_logDisplay->ClearAll();
    m_commMgr->ResetCounter();
}

/**
 * @brief 接收数据：写入日志面板（接收色）
 */
void MainWindow::SlotDataReceived(const QByteArray& data, const QString& fromInfo)
{
    m_logDisplay->AppendRecv(DataFormatter::FormatReceiveLog(data, fromInfo, false));
}

/**
 * @brief 状态变化：刷新状态栏文字 + 写一条系统日志
 */
void MainWindow::SlotStateChanged(ICommunication::State state)
{
    QString text;
    switch (state)
    {
        case ICommunication::State::Disconnected: text = QStringLiteral("已断开"); break;
        case ICommunication::State::Connecting:   text = QStringLiteral("连接中..."); break;
        case ICommunication::State::Connected:    text = QStringLiteral("已连接"); break;
        case ICommunication::State::Error:        text = QStringLiteral("错误"); break;
    }
    m_statusLabel->setText(text);
    LogHandler::Instance()->Log(QStringLiteral("状态变更：%1").arg(text));
}

/**
 * @brief 错误处理：写错误日志 + 状态栏
 */
void MainWindow::SlotErrorOccurred(const QString& errorMsg)
{
    LogHandler::Instance()->Log(errorMsg, LogHandler::LogLevel::Error);
    m_statusLabel->setText(errorMsg);
}

/**
 * @brief 计数变化：刷新状态栏 RX/TX 标签
 */
void MainWindow::SlotCounterChanged(qint64 rx, qint64 tx)
{
    m_rxLabel->setText(QStringLiteral("RX: %1").arg(rx));
    m_txLabel->setText(QStringLiteral("TX: %1").arg(tx));
}
