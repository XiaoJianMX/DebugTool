/**
 * @file formrow.cpp
 * @brief FormRow 实现
 */

#include "formrow.h"
#include "widgets/theme/themedefines.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

FormRow::FormRow(QWidget* parent)
    : QWidget(parent)
{
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(ThemeDefines::Space3());

    // 标签列
    m_label = new QLabel(this);
    m_label->setMinimumWidth(72);
    m_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    root->addWidget(m_label, 0);

    // 字段列（外层 QVBoxLayout，可放 hint）
    m_fieldContainer = new QWidget(this);
    m_fieldLayout = new QVBoxLayout(m_fieldContainer);
    m_fieldLayout->setContentsMargins(0, 0, 0, 0);
    m_fieldLayout->setSpacing(ThemeDefines::Space1());
    root->addWidget(m_fieldContainer, 1);

    m_hint = new QLabel(m_fieldContainer);
    m_hint->setProperty("role", QStringLiteral("caption"));
    m_hint->hide();
    m_fieldLayout->addWidget(m_hint);
}

void FormRow::SetLabel(const QString& text)
{
    m_label->setText(text);
}

void FormRow::SetField(QWidget* field)
{
    if (field == nullptr) return;
    // 插入到 hint 之前
    m_fieldLayout->insertWidget(0, field);
}

void FormRow::SetHint(const QString& hint)
{
    m_hint->setText(hint);
    m_hint->setVisible(!hint.isEmpty());
}
