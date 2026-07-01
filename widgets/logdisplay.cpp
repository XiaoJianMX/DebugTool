/**
 * @file logdisplay.cpp
 * @brief LogDisplay 实现（应用主题系统后版本）
 */

#include "logdisplay.h"
#include "widgets/components/uifactory.h"
#include "widgets/theme/themedefines.h"
#include "widgets/theme/thememanager.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextCursor>
#include <QVBoxLayout>
#include <QStyle>

LogDisplay::LogDisplay(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("logDisplay"));

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(ThemeDefines::Space2());

    // 标题栏
    auto* titleBar = new QHBoxLayout;
    auto* titleLabel = UiFactory::CreateLabel(QStringLiteral("数据日志"), this);
    auto font = titleLabel->font();
    font.setBold(true);
    font.setPointSize(ThemeDefines::FontSizeH1());
    titleLabel->setFont(font);
    titleBar->addWidget(titleLabel);
    titleBar->addStretch();

    auto* autoScrollCheck = new QCheckBox(QStringLiteral("自动滚屏"), this);
    autoScrollCheck->setChecked(true);
    titleBar->addWidget(autoScrollCheck);

    auto* autoWrapCheck = new QCheckBox(QStringLiteral("自动换行"), this);
    titleBar->addWidget(autoWrapCheck);

    auto* clearBtn = UiFactory::CreateButton(QStringLiteral("清除"), this,
                                             UiFactory::ButtonVariant::Ghost,
                                             ThemeDefines::Size::Sm);
    auto* saveBtn = UiFactory::CreateButton(QStringLiteral("保存"), this,
                                            UiFactory::ButtonVariant::Primary,
                                            ThemeDefines::Size::Sm);
    titleBar->addWidget(clearBtn);
    titleBar->addWidget(saveBtn);

    rootLayout->addLayout(titleBar);

    // 日志区
    m_textEdit = new QTextEdit(this);
    m_textEdit->setObjectName(QStringLiteral("logView"));
    m_textEdit->setReadOnly(true);
    m_textEdit->setLineWrapMode(QTextEdit::NoWrap);
    m_textEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_textEdit->setMinimumHeight(ThemeDefines::ControlHeightLg() + 4);
    QFont monoFont(ThemeDefines::FontFamilyMono());
    monoFont.setStyleHint(QFont::Monospace);
    m_textEdit->setFont(monoFont);
    rootLayout->addWidget(m_textEdit, 1);

    // 信号转发
    connect(autoScrollCheck, &QCheckBox::toggled, this, [this](bool checked) {
        SetAutoScroll(checked);
        emit SigAutoScrollToggled(checked);
    });
    connect(autoWrapCheck, &QCheckBox::toggled, this, [this](bool checked) {
        SetAutoWrap(checked);
        emit SigAutoWrapToggled(checked);
    });
    connect(clearBtn, &QPushButton::clicked, this, &LogDisplay::SigClearClicked);
    connect(saveBtn, &QPushButton::clicked, this, &LogDisplay::SigSaveClicked);

    // 主题切换时同步刷新
    connect(ThemeManager::Instance(), &ThemeManager::SigThemeChanged,
            this, &LogDisplay::ApplyTheme);
}

void LogDisplay::AppendText(const QString& text, const QColor& color)
{
    m_textEdit->setTextColor(color);
    m_textEdit->append(text);
    if (m_autoScroll)
    {
        QTextCursor cursor = m_textEdit->textCursor();
        cursor.movePosition(QTextCursor::End);
        m_textEdit->setTextCursor(cursor);
    }
}

void LogDisplay::AppendRecv(const QString& formatted)
{
    AppendText(formatted, QColor(0, 128, 0));
}

void LogDisplay::AppendSend(const QString& formatted)
{
    AppendText(formatted, QColor(0, 102, 204));
}

void LogDisplay::AppendSystem(const QString& text)
{
    AppendText(text, QColor(120, 120, 120));
}

void LogDisplay::ClearAll()
{
    m_textEdit->clear();
}

QString LogDisplay::GetLogText() const
{
    return m_textEdit != nullptr ? m_textEdit->toPlainText() : QString();
}

void LogDisplay::SetAutoScroll(bool enabled)
{
    m_autoScroll = enabled;
}

void LogDisplay::SetAutoWrap(bool enabled)
{
    m_autoWrap = enabled;
    m_textEdit->setLineWrapMode(enabled ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
}

/**
 * @brief 重新应用日志区 QSS（与全局主题一致）
 */
void LogDisplay::ApplyTheme()
{
    // 主题切换时 QSS 已经替换为新主题版本，触发子控件重新 polish 即可
    if (m_textEdit != nullptr)
    {
        m_textEdit->style()->unpolish(m_textEdit);
        m_textEdit->style()->polish(m_textEdit);
    }
}
