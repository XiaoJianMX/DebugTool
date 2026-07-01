/**
 * @file statuspill.cpp
 * @brief StatusPill 实现（通过 ObjectName + kind 属性走 QSS）
 */

#include "statuspill.h"
#include "widgets/theme/themedefines.h"

#include <QHBoxLayout>
#include <QLabel>

namespace
{
    QString KindToString(StatusPill::Kind k)
    {
        switch (k)
        {
            case StatusPill::Kind::Success: return QStringLiteral("Success");
            case StatusPill::Kind::Warning: return QStringLiteral("Warning");
            case StatusPill::Kind::Danger:  return QStringLiteral("Danger");
            case StatusPill::Kind::Info:    return QStringLiteral("Info");
            case StatusPill::Kind::Neutral:
            default:                          return QStringLiteral("Neutral");
        }
    }
}

StatusPill::StatusPill(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("statusPill"));

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    m_label = new QLabel(this);
    m_label->setObjectName(QStringLiteral("pillLabel"));
    m_label->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_label);

    SetKind(Kind::Neutral);
    SetText(QStringLiteral("● 未知"));
}

void StatusPill::SetKind(Kind kind)
{
    m_kind = kind;
    // dynamic property "kind" → QSS [kind="Success"] 选择器
    setProperty("kind", KindToString(kind));
    // 重新 polish 让 QSS 重新应用
    style()->unpolish(this);
    style()->polish(this);
}

void StatusPill::SetText(const QString& text)
{
    m_label->setText(text);
}
