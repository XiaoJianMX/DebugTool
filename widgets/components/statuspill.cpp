/**
 * @file statuspill.cpp
 * @brief StatusPill 实现
 */

#include "statuspill.h"
#include "widgets/theme/themedefines.h"

#include <QHBoxLayout>
#include <QLabel>

StatusPill::StatusPill(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    m_label = new QLabel(this);
    m_label->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_label);

    SetKind(Kind::Neutral);
    SetText(QStringLiteral("● 未知"));
}

void StatusPill::SetKind(Kind kind)
{
    m_kind = kind;
    QString bg, fg;
    switch (kind)
    {
        case Kind::Success: bg = QStringLiteral("#DCFCE7"); fg = QStringLiteral("#15803D"); break;
        case Kind::Warning: bg = QStringLiteral("#FEF3C7"); fg = QStringLiteral("#B45309"); break;
        case Kind::Danger:  bg = QStringLiteral("#FEE2E2"); fg = QStringLiteral("#B91C1C"); break;
        case Kind::Info:    bg = QStringLiteral("#DBEAFE"); fg = QStringLiteral("#1D4ED8"); break;
        case Kind::Neutral:
        default:            bg = QStringLiteral("#E2E8F0"); fg = QStringLiteral("#475569"); break;
    }
    QString style = QStringLiteral(
        "QLabel { background:%1; color:%2; border-radius:%3px; padding:2px 10px; font-size:%4px; }"
    )
        .arg(bg, fg)
        .arg(ThemeDefines::RadiusSm())
        .arg(ThemeDefines::FontSizeCaption());
    m_label->setStyleSheet(style);
}

void StatusPill::SetText(const QString& text)
{
    m_label->setText(text);
}
