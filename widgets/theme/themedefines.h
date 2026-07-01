/**
 * @file themedefines.h
 * @brief UI 设计 Token（设计原子）定义
 *
 * 全部 UI 样式（颜色、字体、间距、圆角、阴影）都通过本文件中的常量引用。
 * 切换主题时只需替换 Token 集合本身，组件与页面代码无需修改。
 *
 * 使用方式：
 * @code
 *     QString qss = QString("background:%1;color:%2")
 *                       .arg(ThemeDefines::ColorPrimary(), ThemeDefines::TextPrimary());
 * @endcode
 *
 * 注：函数返回 const char* 是为兼容 QStringLiteral 风格的字符串拼接。
 */

#pragma once

#include <QString>
#include <QStringList>
#include <QHash>
#include <QVariantMap>

namespace ThemeDefines
{
    /**
     * @brief Token 键值集合（QVariantMap 的强类型别名）
     */
    using QStringMap = QHash<QString, QString>;
    // =========================================================================
    // 色彩系统（Brand & Semantic）
    // =========================================================================

    /** @brief 主题模式 */
    enum class Mode
    {
        Light,
        Dark
    };

    // ---- 主色 / 辅色（Brand） ----
    /** @brief 主色（行动色） */
    QString ColorPrimary();           // #2D7FF9  Light / #4C9AFF Dark
    /** @brief 主色 - 悬停 */
    QString ColorPrimaryHover();
    /** @brief 主色 - 按下 */
    QString ColorPrimaryPressed();
    /** @brief 主色 - 禁用 */
    QString ColorPrimaryDisabled();
    /** @brief 辅色 - 强调 */
    QString ColorAccent();            // #00B8A9

    // ---- 状态色（Semantic） ----
    /** @brief 成功（连接 / 接收） */
    QString ColorSuccess();           // #16A34A
    /** @brief 警告 */
    QString ColorWarning();           // #F59E0B
    /** @brief 错误 / 断开 */
    QString ColorDanger();            // #DC2626
    /** @brief 信息（系统日志） */
    QString ColorInfo();              // #64748B

    // ---- 中性色（Neutral） ----
    /** @brief 文字 - 主 */
    QString TextPrimary();            // #1F2937 / #F1F5F9
    /** @brief 文字 - 次 */
    QString TextSecondary();          // #475569 / #94A3B8
    /** @brief 文字 - 弱 */
    QString TextTertiary();           // #94A3B8
    /** @brief 文字 - 占位 */
    QString TextPlaceholder();        // #CBD5E1
    /** @brief 文字 - 在主色按钮上 */
    QString TextOnPrimary();

    // ---- 背景 / 表面（Background / Surface） ----
    /** @brief 应用整体背景 */
    QString BgApp();                  // #F5F7FA / #0F172A
    /** @brief 面板 / 卡片背景 */
    QString BgSurface();              // #FFFFFF / #1E293B
    /** @brief 浮起表面（弹窗） */
    QString BgElevated();             // #FFFFFF / #1E293B
    /** @brief 次级背景（输入框、Group） */
    QString BgSubtle();               // #F1F5F9 / #334155
    /** @brief Hover 临时背景 */
    QString BgHover();                // #E2E8F0 / #334155

    // ---- 边框 / 分割线 ----
    /** @brief 默认边框 */
    QString BorderDefault();          // #E2E8F0 / #334155
    /** @brief 强边框（聚焦） */
    QString BorderStrong();           // 主色
    /** @brief 分割线 */
    QString Divider();                // #EDF1F7 / #1E293B

    // =========================================================================
    // 排版（Typography）
    // =========================================================================

    /** @brief 正文字体族 */
    QString FontFamily();             // "Segoe UI", "Microsoft YaHei", "PingFang SC"
    /** @brief 等宽字体族（日志区） */
    QString FontFamilyMono();         // "Consolas", "Cascadia Code", "Courier New"

    /** @brief 字号 - 超大（窗口标题） */
    int FontSizeH0();
    /** @brief 字号 - 一级标题（GroupBox） */
    int FontSizeH1();
    /** @brief 字号 - 二级标题（Section） */
    int FontSizeH2();
    /** @brief 字号 - 正文 */
    int FontSizeBody();
    /** @brief 字号 - 辅助 */
    int FontSizeCaption();
    /** @brief 字号 - 微小（状态栏） */
    int FontSizeMicro();

    /** @brief 行高系数 */
    int LineHeight();

    // =========================================================================
    // 间距 / 圆角 / 边框
    // =========================================================================

    /** @brief 基础间距 4 */
    int Space1();
    /** @brief 间距 8 */
    int Space2();
    /** @brief 间距 12 */
    int Space3();
    /** @brief 间距 16 */
    int Space4();
    /** @brief 间距 24 */
    int Space5();
    /** @brief 间距 32 */
    int Space6();

    /** @brief 圆角 - 小（输入框/复选） */
    int RadiusSm();
    /** @brief 圆角 - 中（按钮/卡片） */
    int RadiusMd();
    /** @brief 圆角 - 大（弹窗） */
    int RadiusLg();

    /** @brief 边框宽度 */
    int BorderWidth();
    /** @brief 焦点边框宽度 */
    int FocusBorderWidth();

    // =========================================================================
    // 尺寸（控件尺寸变体）
    // =========================================================================

    /** @brief 控件高度 - 小 */
    int ControlHeightSm();
    /** @brief 控件高度 - 中（默认） */
    int ControlHeightMd();
    /** @brief 控件高度 - 大 */
    int ControlHeightLg();

    /** @brief 左侧面板默认宽度 */
    int LeftPanelWidth();
    /** @brief 主窗口默认宽度 */
    int WindowDefaultWidth();
    /** @brief 主窗口默认高度 */
    int WindowDefaultHeight();

    // =========================================================================
    // 响应式断点
    // =========================================================================

    /** @brief 断点 - 中屏 */
    int BreakpointMd();
    /** @brief 断点 - 大屏 */
    int BreakpointLg();
    /** @brief 断点 - 超大屏 */
    int BreakpointXl();

    // =========================================================================
    // 字号变体
    // =========================================================================

    /** @brief 控件尺寸枚举 */
    enum class Size
    {
        Sm,    ///< 小
        Md,    ///< 中（默认）
        Lg     ///< 大
    };

    // =========================================================================
    // 辅助
    // =========================================================================

    /**
     * @brief 将 px 数值转 QSS 友好的字符串（"12px"）
     */
    QString Px(int value);

    /**
     * @brief 获取当前生效的主题模式
     */
    Mode CurrentMode();

    /**
     * @brief 设置当前模式（仅 ThemeManager 调用，对外隐藏）
     */
    void SetModeInternal(Mode mode);

    /**
     * @brief 把当前主题所有 Token 输出为 QStringMap（供 QSS 模板 {{KEY}} 替换）
     *
     * 键集（不随主题变化）：
     * - 颜色类：ColorPrimary/ColorPrimaryHover/.../Text/Bg/Border/Divider
     * - 字体类：FontFamily/FontFamilyMono
     * - 尺寸类：Space1..6/RadiusSm/Md/Lg/BorderWidth/FocusBorderWidth
     * - 控件类：ControlHeightSm/Md/Lg
     *
     * QSS 中用 %1..%N 索引或 {{KEY}} 占位符引用。
     */
    QStringMap ExportTokens();

    /**
     * @brief 把 QStringMap 应用到 QSS 模板字符串：替换 {{KEY}} 占位符
     */
    QString ApplyTokens(const QString& qssTemplate, const QStringMap& tokens);
}
