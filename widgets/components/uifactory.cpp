/**
 * @file uifactory.cpp
 * @brief UiFactory 实现
 */

#include "uifactory.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QSizePolicy>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>

namespace UiFactory
{
    namespace
    {
        QString ButtonVariantToString(ButtonVariant v)
        {
            switch (v)
            {
                case ButtonVariant::Primary: return QStringLiteral("primary");
                case ButtonVariant::Danger:  return QStringLiteral("danger");
                case ButtonVariant::Ghost:   return QStringLiteral("ghost");
                case ButtonVariant::Default:
                default:                      return QString();
            }
        }

        QString SizeToString(ThemeDefines::Size s)
        {
            switch (s)
            {
                case ThemeDefines::Size::Sm: return QStringLiteral("sm");
                case ThemeDefines::Size::Lg: return QStringLiteral("lg");
                case ThemeDefines::Size::Md:
                default:                      return QStringLiteral("md");
            }
        }
    }

    QPushButton* CreateButton(const QString& text, QWidget* parent,
                              ButtonVariant variant, ThemeDefines::Size size)
    {
        auto* btn = new QPushButton(text, parent);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFocusPolicy(Qt::StrongFocus);
        ApplyButtonVariant(btn, variant);
        ApplySize(btn, size);
        // 按 size 设置默认 min-height，确保按钮有合理高度。
        // 重要：这一步必须在 QSS 加载之后 / 之前都生效，
        // 因为我们这里不写 min-height QSS，Qt 属性的 setMinimumHeight
        // 可以被调用方后续 setMinimumHeight(80) 真正覆盖。
        // 若在 QSS 里写 min-height，会以样式表优先级压过这里。
        switch (size)
        {
            case ThemeDefines::Size::Sm: btn->setMinimumHeight(ThemeDefines::ControlHeightSm()); break;
            case ThemeDefines::Size::Md: btn->setMinimumHeight(ThemeDefines::ControlHeightMd()); break;
            case ThemeDefines::Size::Lg: btn->setMinimumHeight(ThemeDefines::ControlHeightLg()); break;
        }
        return btn;
    }

    QLineEdit* CreateLineEdit(const QString& placeholder, QWidget* parent,
                              ThemeDefines::Size size)
    {
        auto* edit = new QLineEdit(parent);
        edit->setPlaceholderText(placeholder);
        edit->setClearButtonEnabled(true);
        ApplySize(edit, size);
        return edit;
    }

    QPlainTextEdit* CreatePlainTextEdit(const QString& placeholder, QWidget* parent)
    {
        auto* edit = new QPlainTextEdit(parent);
        edit->setPlaceholderText(placeholder);
        return edit;
    }

    QComboBox* CreateComboBox(QWidget* parent, ThemeDefines::Size size)
    {
        auto* combo = new QComboBox(parent);
        // 水平方向设 Expanding：父布局 stretch=1 时一定会拉满，
        // 避免 Preferred 在某些组合下"按 sizeHint 撑死、不随窗体缩放"。
        // 垂直保持 Fixed（高度由 min-height QSS / QSS 控件尺寸控制）。
        combo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        ApplySize(combo, size);
        return combo;
    }

    QLabel* CreateLabel(const QString& text, QWidget* parent, const QString& role)
    {
        auto* lbl = new QLabel(text, parent);
        if (!role.isEmpty())
        {
            lbl->setProperty("role", role);
        }
        return lbl;
    }

    QGroupBox* CreateGroupBox(const QString& title, QWidget* parent)
    {
        auto* gb = new QGroupBox(title, parent);
        return gb;
    }

    QCheckBox* CreateCheckBox(const QString& text, QWidget* parent)
    {
        return new QCheckBox(text, parent);
    }

    QRadioButton* CreateRadioButton(const QString& text, QWidget* parent)
    {
        return new QRadioButton(text, parent);
    }

    QSpinBox* CreateSpinBox(QWidget* parent)
    {
        auto* sp = new QSpinBox(parent);
        sp->setRange(0, 65535);
        ApplySize(sp, ThemeDefines::Size::Md);
        return sp;
    }

    void ApplyButtonVariant(QPushButton* btn, ButtonVariant variant)
    {
        if (btn == nullptr) return;
        const QString v = ButtonVariantToString(variant);
        if (v.isEmpty())
        {
            btn->setProperty("variant", QVariant());
        }
        else
        {
            btn->setProperty("variant", v);
        }
        // dynamic property 改变后需要重新触发样式
        btn->style()->unpolish(btn);
        btn->style()->polish(btn);
    }

    void ApplySize(QWidget* w, ThemeDefines::Size size)
    {
        if (w == nullptr) return;
        w->setProperty("size", SizeToString(size));
    }
}
