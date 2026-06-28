/**
 * @file themestyles.cpp
 * @brief 全局 QSS 生成（Light / Dark 两套）
 *
 * 设计原则：
 * - 只引用 ThemeDefines 中的 Token，主题色板切换时本文件无需修改。
 * - 提供 3 档控件尺寸（Sm/Md/Lg）的 objectName 后缀：*-sm / *-md / *-lg。
 * - 响应式策略：使用 min-width 配合 min-height 让控件在 dpi 变化时自动等比缩放。
 */

#include "themestyles.h"
#include "themedefines.h"

#include <QStringBuilder>

namespace
{
    // 控制尺寸
    QString SizeToken(ThemeDefines::Size size)
    {
        switch (size)
        {
            case ThemeDefines::Size::Sm: return QStringLiteral("sm");
            case ThemeDefines::Size::Lg: return QStringLiteral("lg");
            case ThemeDefines::Size::Md:
            default:                      return QStringLiteral("md");
        }
    }

    int ControlHeight(ThemeDefines::Size size)
    {
        switch (size)
        {
            case ThemeDefines::Size::Sm: return ThemeDefines::ControlHeightSm();
            case ThemeDefines::Size::Lg: return ThemeDefines::ControlHeightLg();
            case ThemeDefines::Size::Md:
            default:                      return ThemeDefines::ControlHeightMd();
        }
    }
}

QString ThemeStyles::BuildGlobalQss(ThemeDefines::Mode mode)
{
    Q_UNUSED(mode); // 当前样式是 Token 驱动的，mode 仅用于未来扩展

    // ---------------- 基础令牌 ----------------
    const QString fontFamily   = ThemeDefines::FontFamily();
    const QString textPrimary  = ThemeDefines::TextPrimary();
    const QString textSec      = ThemeDefines::TextSecondary();
    const QString textTert     = ThemeDefines::TextTertiary();
    const QString textPh       = ThemeDefines::TextPlaceholder();
    const QString bgApp        = ThemeDefines::BgApp();
    const QString bgSurface    = ThemeDefines::BgSurface();
    const QString bgSubtle     = ThemeDefines::BgSubtle();
    const QString bgHover      = ThemeDefines::BgHover();
    const QString divider      = ThemeDefines::Divider();
    const QString border       = ThemeDefines::BorderDefault();
    const QString borderStrong = ThemeDefines::BorderStrong();
    const QString primary      = ThemeDefines::ColorPrimary();
    const QString primaryHov   = ThemeDefines::ColorPrimaryHover();
    const QString primaryPrs   = ThemeDefines::ColorPrimaryPressed();
    const QString primaryDis   = ThemeDefines::ColorPrimaryDisabled();
    const QString danger       = ThemeDefines::ColorDanger();
    const QString success      = ThemeDefines::ColorSuccess();
    const QString onPrimary    = ThemeDefines::TextOnPrimary();

    const QString radiusSm = ThemeDefines::Px(ThemeDefines::RadiusSm());
    const QString radiusMd = ThemeDefines::Px(ThemeDefines::RadiusMd());
    const QString radiusLg = ThemeDefines::Px(ThemeDefines::RadiusLg());
    const QString borderW  = ThemeDefines::Px(ThemeDefines::BorderWidth());
    const QString focusBW  = ThemeDefines::Px(ThemeDefines::FocusBorderWidth());

    // ---------------- 全局基础 ----------------
    const QString base =
        QStringLiteral(R"(
        /* ========== 全局基础 ========== */
        * {
            font-family: %1;
        }
        QMainWindow, QWidget#centralWidget {
            background: %2;
            color: %3;
        }
        QWidget {
            color: %3;
            font-size: %4px;
        }
        QLabel {
            color: %3;
            background: transparent;
        }
        QLabel[role="caption"] {
            color: %5;
            font-size: %6px;
        }
        QLabel[role="muted"] {
            color: %7;
        }

        /* ========== 分组 / 卡片 ========== */
        QGroupBox {
            background: %8;
            border: %9 solid %10;
            border-radius: %11;
            margin-top: 14px;
            padding: %12 %13 %13 %13;
            font-weight: 600;
            color: %3;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 6px;
            color: %3;
            background: %8;
        }

        /* ========== 按钮 ========== */
        QPushButton {
            min-height: %14px;
            padding: 0 %13;
            border: %9 solid %10;
            border-radius: %11;
            background: %8;
            color: %3;
        }
        QPushButton:hover  { background: %15; border-color: %16; }
        QPushButton:pressed{ background: %16; color: %17; }
        QPushButton:disabled { color: %7; background: %8; border-color: %10; }

        QPushButton[variant="primary"] {
            background: %16;
            color: %17;
            border: none;
        }
        QPushButton[variant="primary"]:hover  { background: %18; }
        QPushButton[variant="primary"]:pressed{ background: %19; }
        QPushButton[variant="primary"]:disabled{ background: %20; color: %17; }

        QPushButton[variant="danger"] {
            background: %21;
            color: %17;
            border: none;
        }
        QPushButton[variant="danger"]:hover { background: #B91C1C; }

        QPushButton[variant="ghost"] {
            background: transparent;
            border: %9 solid %10;
        }
        QPushButton[variant="ghost"]:hover { background: %15; }

        /* 尺寸变体 */
        QPushButton[size="sm"] { min-height: %22px; padding: 0 10px; }
        QPushButton[size="lg"] { min-height: %23px; padding: 0 18px; font-size: %24px; }

        /* ========== 输入框 ========== */
        QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
            background: %8;
            color: %3;
            border: %9 solid %10;
            border-radius: %11;
            padding: 4px 8px;
            selection-background-color: %16;
            selection-color: %17;
        }
        QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus,
        QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus {
            border: %25 solid %16;
        }
        QLineEdit[readOnly="true"] {
            background: %15;
            color: %5;
        }
        QLineEdit[size="sm"], QComboBox[size="sm"] { min-height: %22px; }
        QLineEdit[size="lg"], QComboBox[size="lg"] { min-height: %23px; }

        QComboBox::drop-down {
            border: none;
            border-left: 1px solid %10;
            width: 26px;
            background: %15;
            subcontrol-origin: padding;
            subcontrol-position: top right;
        }
        QComboBox::drop-down:hover { background: %16; }
        QComboBox::down-arrow {
            image: none;
            width: 0; height: 0;
            border-left: 5px solid transparent;
            border-right: 5px solid transparent;
            border-top: 6px solid %3;
            margin: 0 6px;
        }
        QComboBox::drop-down:hover::down-arrow {
            border-top-color: %17;
        }
        QComboBox::drop-down:on {
            /* 弹出时箭头翻转 */
        }
        QComboBox::drop-down:on::down-arrow {
            border-top: none;
            border-bottom: 6px solid %3;
        }
        QComboBox QAbstractItemView {
            background: %8;
            color: %3;
            border: %9 solid %10;
            border-radius: %11;
            selection-background-color: %16;
            selection-color: %17;
            padding: 4px;
            outline: none;
        }

        /* ========== 单选 / 复选 ========== */
        QRadioButton, QCheckBox {
            color: %3;
            spacing: 8px;
            background: transparent;
            padding: 2px 0;
        }
        QRadioButton::indicator, QCheckBox::indicator {
            width: 16px; height: 16px;
        }
        QCheckBox::indicator {
            border-radius: 3px;
        }
        QRadioButton::indicator {
            border-radius: 8px;
        }
        QRadioButton::indicator, QCheckBox::indicator {
            border: 1.5px solid %10;
            background: %8;
        }
        QRadioButton::indicator:hover, QCheckBox::indicator:hover {
            border-color: %16;
        }
        QRadioButton::indicator:checked, QCheckBox::indicator:checked {
            background: %16;
            border-color: %16;
        }
        /* 复选框对勾：用内联 SVG 图像（Qt 支持 data URI） */
        QCheckBox::indicator:checked {
            image: url("data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'><path d='M3.5 8.5 L6.5 11.5 L12.5 4.5' stroke='white' stroke-width='2' fill='none' stroke-linecap='round' stroke-linejoin='round'/></svg>");
        }
        /* 单选圆点：同样 SVG */
        QRadioButton::indicator:checked {
            image: url("data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'><circle cx='8' cy='8' r='3.5' fill='white'/></svg>");
        }
        QRadioButton::indicator:disabled, QCheckBox::indicator:disabled {
            background: %15;
            border-color: %10;
        }

        /* ========== 菜单栏 ========== */
        QMenuBar {
            background: %8;
            color: %3;
            border-bottom: %9 solid %10;
            padding: 2px 4px;
        }
        QMenuBar::item {
            background: transparent;
            padding: 4px 10px;
            border-radius: %11;
            color: %3;
        }
        QMenuBar::item:selected { background: %15; }
        QMenuBar::item:pressed  { background: %16; color: %17; }
        QMenu {
            background: %8;
            color: %3;
            border: %9 solid %10;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 22px;
            border-radius: %11;
        }
        QMenu::item:selected { background: %16; color: %17; }
        QMenu::separator {
            height: 1px;
            background: %10;
            margin: 4px 8px;
        }

        /* ========== 状态栏 ========== */
        QStatusBar {
            background: %8;
            color: %5;
            border-top: %9 solid %10;
        }
        QStatusBar::item { border: none; }
        QStatusBar QLabel { color: %5; padding: 0 8px; }
        QStatusBar QLabel[role="counter"] {
            color: %5; font-family: %26; min-width: 90px;
        }

        /* ========== 滚动条 ========== */
        QScrollBar:vertical {
            background: transparent; width: 10px; margin: 0;
        }
        QScrollBar::handle:vertical {
            background: %10; border-radius: 5px; min-height: 24px;
        }
        QScrollBar::handle:vertical:hover { background: %16; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollBar:horizontal {
            background: transparent; height: 10px; margin: 0;
        }
        QScrollBar::handle:horizontal {
            background: %10; border-radius: 5px; min-width: 24px;
        }
        QScrollBar::handle:horizontal:hover { background: %16; }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }

        /* ========== ToolTip ========== */
        QToolTip {
            color: %3;
            background: %8;
            border: %9 solid %10;
            border-radius: %11;
            padding: 4px 8px;
        }

        /* ========== 分割线 ========== */
        QFrame[role="divider"] {
            background: %10;
            max-height: 1px; min-height: 1px; border: none;
        }
    )")
        .arg(fontFamily)            // 1
        .arg(bgApp)                 // 2
        .arg(textPrimary)           // 3
        .arg(ThemeDefines::FontSizeBody()) // 4
        .arg(textSec)               // 5
        .arg(ThemeDefines::FontSizeCaption()) // 6
        .arg(textTert)              // 7
        .arg(bgSurface)             // 8
        .arg(borderW)               // 9
        .arg(border)                // 10
        .arg(radiusSm)              // 11
        .arg(ThemeDefines::Px(ThemeDefines::Space2()))  // 12
        .arg(ThemeDefines::Px(ThemeDefines::Space3()))  // 13
        .arg(ThemeDefines::ControlHeightMd())           // 14
        .arg(bgHover)               // 15
        .arg(primary)               // 16
        .arg(onPrimary)             // 17
        .arg(primaryHov)            // 18
        .arg(primaryPrs)            // 19
        .arg(primaryDis)            // 20
        .arg(danger)                // 21
        .arg(ThemeDefines::ControlHeightSm())           // 22
        .arg(ThemeDefines::ControlHeightLg())           // 23
        .arg(ThemeDefines::FontSizeH1())               // 24
        .arg(focusBW)               // 25
        .arg(ThemeDefines::FontFamilyMono());           // 26

    return base;
}

QString ThemeStyles::BuildLogQss(ThemeDefines::Mode mode)
{
    // 日志区：与全局背景形成对比，区分"内容区"和"控件"
    const QString bg = (mode == ThemeDefines::Mode::Light)
                           ? QStringLiteral("#FAFBFC")
                           : QStringLiteral("#0B1220");
    const QString text = (mode == ThemeDefines::Mode::Light)
                             ? QStringLiteral("#0F172A")
                             : QStringLiteral("#E2E8F0");
    return QStringLiteral(
        "QTextEdit {"
        "  background: %1;"
        "  color: %2;"
        "  border: 1px solid %3;"
        "  border-radius: %4px;"
        "  padding: 8px;"
        "  font-family: %5;"
        "  font-size: %6px;"
        "  selection-background-color: %7;"
        "}"
    )
        .arg(bg)
        .arg(text)
        .arg(ThemeDefines::BorderDefault())
        .arg(ThemeDefines::RadiusMd())
        .arg(ThemeDefines::FontFamilyMono())
        .arg(ThemeDefines::FontSizeBody())
        .arg(ThemeDefines::ColorPrimary());
}
