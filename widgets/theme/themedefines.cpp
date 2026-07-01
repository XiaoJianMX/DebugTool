/**
 * @file themedefines.cpp
 * @brief 设计 Token 实现
 *
 * 通过 ThemeManager 的 SetMode 切换当前模式，
 * 所有 getter 依据 CurrentMode() 在两套色板之间路由。
 */

#include "themedefines.h"
#include "thememanager.h"

namespace ThemeDefines
{
    static Mode s_mode = Mode::Light;

    // ---- 品牌色（两套主题） ----
    static const QString kPrimaryLight = QStringLiteral("#2D7FF9");
    static const QString kPrimaryDark  = QStringLiteral("#4C9AFF");
    static const QString kPrimaryHoverLight = QStringLiteral("#1E6FE0");
    static const QString kPrimaryHoverDark  = QStringLiteral("#6CADFF");
    static const QString kPrimaryPressedLight = QStringLiteral("#1858C2");
    static const QString kPrimaryPressedDark  = QStringLiteral("#3B86EA");
    static const QString kPrimaryDisabledLight = QStringLiteral("#9CC2FA");
    static const QString kPrimaryDisabledDark  = QStringLiteral("#3A557A");
    static const QString kAccentLight = QStringLiteral("#00B8A9");
    static const QString kAccentDark  = QStringLiteral("#2DD4BF");

    // ---- 状态色（共享） ----
    static const QString kSuccess = QStringLiteral("#16A34A");
    static const QString kWarning = QStringLiteral("#F59E0B");
    static const QString kDanger  = QStringLiteral("#DC2626");
    static const QString kInfo    = QStringLiteral("#64748B");

    // ---- 中性色（两套主题） ----
    static const QString kTextPrimaryLight    = QStringLiteral("#1F2937");
    static const QString kTextPrimaryDark     = QStringLiteral("#F1F5F9");
    static const QString kTextSecondaryLight  = QStringLiteral("#475569");
    static const QString kTextSecondaryDark   = QStringLiteral("#94A3B8");
    static const QString kTextTertiaryLight   = QStringLiteral("#94A3B8");
    static const QString kTextTertiaryDark    = QStringLiteral("#64748B");
    static const QString kTextPlaceholderLight= QStringLiteral("#CBD5E1");
    static const QString kTextPlaceholderDark = QStringLiteral("#475569");

    // ---- 背景（两套主题） ----
    static const QString kBgAppLight    = QStringLiteral("#F5F7FA");
    static const QString kBgAppDark     = QStringLiteral("#0F172A");
    static const QString kBgSurfaceLight= QStringLiteral("#FFFFFF");
    static const QString kBgSurfaceDark = QStringLiteral("#1E293B");
    static const QString kBgSubtleLight = QStringLiteral("#F1F5F9");
    static const QString kBgSubtleDark  = QStringLiteral("#334155");
    static const QString kBgHoverLight  = QStringLiteral("#E2E8F0");
    static const QString kBgHoverDark   = QStringLiteral("#334155");
    static const QString kDividerLight  = QStringLiteral("#EDF1F7");
    static const QString kDividerDark   = QStringLiteral("#1E293B");
    static const QString kBorderLight   = QStringLiteral("#E2E8F0");
    static const QString kBorderDark    = QStringLiteral("#334155");

    // ---- 字体（跨平台） ----
    static const QString kFontFamily = QStringLiteral("\"Segoe UI\", \"Microsoft YaHei\", \"PingFang SC\", sans-serif");
    static const QString kFontMono   = QStringLiteral("Consolas, \"Cascadia Code\", \"Courier New\", monospace");

    // ---- 工具 ----
    QString Px(int value) { return QStringLiteral("%1px").arg(value); }
    Mode CurrentMode() { return s_mode; }

    // ---- 模式切换 ----
    void SetModeInternal(Mode mode) { s_mode = mode; }

    // ---- 路由 ----
    QString ColorPrimary()        { return s_mode == Mode::Light ? kPrimaryLight : kPrimaryDark; }
    QString ColorPrimaryHover()   { return s_mode == Mode::Light ? kPrimaryHoverLight : kPrimaryHoverDark; }
    QString ColorPrimaryPressed() { return s_mode == Mode::Light ? kPrimaryPressedLight : kPrimaryPressedDark; }
    QString ColorPrimaryDisabled(){ return s_mode == Mode::Light ? kPrimaryDisabledLight : kPrimaryDisabledDark; }
    QString ColorAccent()         { return s_mode == Mode::Light ? kAccentLight : kAccentDark; }
    QString ColorSuccess()        { return kSuccess; }
    QString ColorWarning()        { return kWarning; }
    QString ColorDanger()         { return kDanger; }
    QString ColorInfo()           { return kInfo; }

    QString TextPrimary()    { return s_mode == Mode::Light ? kTextPrimaryLight : kTextPrimaryDark; }
    QString TextSecondary()  { return s_mode == Mode::Light ? kTextSecondaryLight : kTextSecondaryDark; }
    QString TextTertiary()   { return s_mode == Mode::Light ? kTextTertiaryLight : kTextTertiaryDark; }
    QString TextPlaceholder(){ return s_mode == Mode::Light ? kTextPlaceholderLight : kTextPlaceholderDark; }
    QString TextOnPrimary()  { return QStringLiteral("#FFFFFF"); }

    QString BgApp()     { return s_mode == Mode::Light ? kBgAppLight : kBgAppDark; }
    QString BgSurface() { return s_mode == Mode::Light ? kBgSurfaceLight : kBgSurfaceDark; }
    QString BgElevated(){ return BgSurface(); }
    QString BgSubtle()  { return s_mode == Mode::Light ? kBgSubtleLight : kBgSubtleDark; }
    QString BgHover()   { return s_mode == Mode::Light ? kBgHoverLight : kBgHoverDark; }
    QString Divider()    { return s_mode == Mode::Light ? kDividerLight : kDividerDark; }
    QString BorderDefault() { return s_mode == Mode::Light ? kBorderLight : kBorderDark; }
    QString BorderStrong()  { return ColorPrimary(); }

    QString FontFamily()    { return kFontFamily; }
    QString FontFamilyMono(){ return kFontMono; }

    int FontSizeH0()    { return 18; }
    int FontSizeH1()    { return 14; }
    int FontSizeH2()    { return 13; }
    int FontSizeBody()  { return 12; }
    int FontSizeCaption(){ return 11; }
    int FontSizeMicro() { return 10; }
    int LineHeight()    { return 16; }

    int Space1() { return 4; }
    int Space2() { return 8; }
    int Space3() { return 12; }
    int Space4() { return 16; }
    int Space5() { return 24; }
    int Space6() { return 32; }

    int RadiusSm() { return 4; }
    int RadiusMd() { return 6; }
    int RadiusLg() { return 10; }

    int BorderWidth()      { return 1; }
    int FocusBorderWidth() { return 2; }

    int ControlHeightSm() { return 20; }
    int ControlHeightMd() { return 24; }
    int ControlHeightLg() { return 28; }

    int LeftPanelWidth()      { return 320; }
    int WindowDefaultWidth()  { return 1100; }
    int WindowDefaultHeight() { return 660; }

    int BreakpointMd() { return 900; }
    int BreakpointLg() { return 1280; }
    int BreakpointXl() { return 1600; }

    /**
     * @brief 导出全部 Token 为字符串映射，供 QSS 模板替换
     */
    QStringMap ExportTokens()
    {
        QStringMap m;
        // 颜色
        m.insert(QStringLiteral("ColorPrimary"),         ColorPrimary());
        m.insert(QStringLiteral("ColorPrimaryHover"),    ColorPrimaryHover());
        m.insert(QStringLiteral("ColorPrimaryPressed"),  ColorPrimaryPressed());
        m.insert(QStringLiteral("ColorPrimaryDisabled"), ColorPrimaryDisabled());
        m.insert(QStringLiteral("ColorAccent"),          ColorAccent());
        m.insert(QStringLiteral("ColorSuccess"),         ColorSuccess());
        m.insert(QStringLiteral("ColorWarning"),         ColorWarning());
        m.insert(QStringLiteral("ColorDanger"),          ColorDanger());
        m.insert(QStringLiteral("ColorInfo"),            ColorInfo());
        // 文字
        m.insert(QStringLiteral("TextPrimary"),          TextPrimary());
        m.insert(QStringLiteral("TextSecondary"),        TextSecondary());
        m.insert(QStringLiteral("TextTertiary"),         TextTertiary());
        m.insert(QStringLiteral("TextPlaceholder"),      TextPlaceholder());
        m.insert(QStringLiteral("TextOnPrimary"),        TextOnPrimary());
        // 背景
        m.insert(QStringLiteral("BgApp"),                BgApp());
        m.insert(QStringLiteral("BgSurface"),            BgSurface());
        m.insert(QStringLiteral("BgElevated"),           BgElevated());
        m.insert(QStringLiteral("BgSubtle"),             BgSubtle());
        m.insert(QStringLiteral("BgHover"),              BgHover());
        // 边框/分割线
        m.insert(QStringLiteral("BorderDefault"),        BorderDefault());
        m.insert(QStringLiteral("BorderStrong"),         BorderStrong());
        m.insert(QStringLiteral("Divider"),              Divider());
        // 字体
        m.insert(QStringLiteral("FontFamily"),           FontFamily());
        m.insert(QStringLiteral("FontFamilyMono"),       FontFamilyMono());
        m.insert(QStringLiteral("FontSizeBody"),         Px(FontSizeBody()));
        m.insert(QStringLiteral("FontSizeCaption"),      Px(FontSizeCaption()));
        m.insert(QStringLiteral("FontSizeH1"),           Px(FontSizeH1()));
        // 间距
        m.insert(QStringLiteral("Space1"),               Px(Space1()));
        m.insert(QStringLiteral("Space2"),               Px(Space2()));
        m.insert(QStringLiteral("Space3"),               Px(Space3()));
        m.insert(QStringLiteral("Space4"),               Px(Space4()));
        m.insert(QStringLiteral("Space5"),               Px(Space5()));
        m.insert(QStringLiteral("Space6"),               Px(Space6()));
        // 圆角
        m.insert(QStringLiteral("RadiusSm"),             Px(RadiusSm()));
        m.insert(QStringLiteral("RadiusMd"),             Px(RadiusMd()));
        m.insert(QStringLiteral("RadiusLg"),             Px(RadiusLg()));
        // 边框
        m.insert(QStringLiteral("BorderWidth"),          Px(BorderWidth()));
        m.insert(QStringLiteral("FocusBorderWidth"),     Px(FocusBorderWidth()));
        // 控件尺寸
        m.insert(QStringLiteral("ControlHeightSm"),      Px(ControlHeightSm()));
        m.insert(QStringLiteral("ControlHeightMd"),      Px(ControlHeightMd()));
        m.insert(QStringLiteral("ControlHeightLg"),      Px(ControlHeightLg()));
        // 资源路径（按主题切换）
        m.insert(QStringLiteral("PulldownIcon"),
                 s_mode == Mode::Dark
                     ? QStringLiteral(":/icons/pulldown_b.png")
                     : QStringLiteral(":/icons/pulldown_l.png"));
        return m;
    }

    /**
     * @brief 把 {{KEY}} 占位符替换为对应值
     */
    QString ApplyTokens(const QString& qssTemplate, const QStringMap& tokens)
    {
        QString result = qssTemplate;
        for (auto it = tokens.constBegin(); it != tokens.constEnd(); ++it)
        {
            result.replace(QStringLiteral("{{%1}}").arg(it.key()), it.value());
        }
        return result;
    }
}
