/**
 * @file logdisplay.cpp
 * @brief LogDisplay 实现
 */

#include "logdisplay.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextCursor>
#include <QVBoxLayout>

/**
 * @brief 构造控件并搭建"标题栏 + 日志区"两层布局
 *
 * 标题栏从左到右依次为：日志标题、自动滚屏、自动换行、清除、保存。
 */
LogDisplay::LogDisplay(QWidget* parent)
    : QWidget(parent)
{
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(4);

    // 标题栏
    auto* titleBar = new QHBoxLayout;
    auto* titleLabel = new QLabel(QStringLiteral("数据日志"), this);
    auto font = titleLabel->font();
    font.setBold(true);
    titleLabel->setFont(font);
    titleBar->addWidget(titleLabel);
    titleBar->addStretch();

    auto* autoScrollCheck = new QCheckBox(QStringLiteral("自动滚屏"), this);
    autoScrollCheck->setChecked(true);
    titleBar->addWidget(autoScrollCheck);

    auto* autoWrapCheck = new QCheckBox(QStringLiteral("自动换行"), this);
    titleBar->addWidget(autoWrapCheck);

    auto* clearBtn = new QPushButton(QStringLiteral("清除"), this);
    auto* saveBtn = new QPushButton(QStringLiteral("保存"), this);
    titleBar->addWidget(clearBtn);
    titleBar->addWidget(saveBtn);

    rootLayout->addLayout(titleBar);

    // 日志区
    m_textEdit = new QTextEdit(this);
    m_textEdit->setReadOnly(true);
    m_textEdit->setLineWrapMode(QTextEdit::NoWrap);
    QFont monoFont(QStringLiteral("Consolas"));
    monoFont.setStyleHint(QFont::Monospace);
    m_textEdit->setFont(monoFont);
    rootLayout->addWidget(m_textEdit, 1);

    // 复选框与按钮事件转发为信号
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
}

/**
 * @brief 以指定颜色追加文本，并在自动滚屏开启时把光标滚到底部
 */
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

/**
 * @brief 接收色追加（绿色 0x008000）
 */
void LogDisplay::AppendRecv(const QString& formatted)
{
    AppendText(formatted, QColor(0, 128, 0));
}

/**
 * @brief 发送色追加（蓝色 0x0066CC）
 */
void LogDisplay::AppendSend(const QString& formatted)
{
    AppendText(formatted, QColor(0, 102, 204));
}

/**
 * @brief 系统色追加（灰色 0x787878）
 */
void LogDisplay::AppendSystem(const QString& text)
{
    AppendText(text, QColor(120, 120, 120));
}

/**
 * @brief 清空日志区
 */
void LogDisplay::ClearAll()
{
    m_textEdit->clear();
}

/**
 * @brief 设置是否自动滚屏
 */
void LogDisplay::SetAutoScroll(bool enabled)
{
    m_autoScroll = enabled;
}

/**
 * @brief 设置是否自动换行（同时切换底层 LineWrapMode）
 */
void LogDisplay::SetAutoWrap(bool enabled)
{
    m_autoWrap = enabled;
    m_textEdit->setLineWrapMode(enabled ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
}
