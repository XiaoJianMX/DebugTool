/**
 * @file formrow.cpp
 * @brief FormRow 实现（通过 ObjectName + 内部控件 ObjectName 走 QSS）
 */

#include "formrow.h"
#include "widgets/theme/themedefines.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

FormRow::FormRow(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("formRow"));

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(ThemeDefines::Space2());

    m_label = new QLabel(this);
    m_label->setObjectName(QStringLiteral("rowLabel"));
    m_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    root->addWidget(m_label, 0);

    m_fieldContainer = new QWidget(this);
    auto* fieldLayout = new QVBoxLayout(m_fieldContainer);
    fieldLayout->setContentsMargins(0, 0, 0, 0);
    fieldLayout->setSpacing(ThemeDefines::Space1());
    root->addWidget(m_fieldContainer, 1);

    m_hint = new QLabel(m_fieldContainer);
    m_hint->setObjectName(QStringLiteral("rowHint"));
    m_hint->setProperty("role", QStringLiteral("caption"));
    m_hint->hide();
    fieldLayout->addWidget(m_hint);
}

void FormRow::SetLabel(const QString& text)
{
    m_label->setText(text);
}

void FormRow::SetField(QWidget* field)
{
    if (field == nullptr) return;
    m_fieldLayout = qobject_cast<QVBoxLayout*>(m_fieldContainer->layout());
    if (m_fieldLayout != nullptr)
    {
        m_fieldLayout->insertWidget(0, field);
    }
}

void FormRow::SetHint(const QString& hint)
{
    m_hint->setText(hint);
    m_hint->setVisible(!hint.isEmpty());
}
