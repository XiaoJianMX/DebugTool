/**
 * @file responsiveutils.h
 * @brief 响应式工具：断点判定与布局比例缩放
 */

#pragma once

#include <QSize>
#include <QRect>

namespace ResponsiveUtils
{
    /**
     * @brief 屏幕尺寸档位
     */
    enum class Tier
    {
        Compact,   ///< < BreakpointMd
        Medium,    ///< BreakpointMd ~ BreakpointLg
        Large,     ///< >= BreakpointLg
        XLarge     ///< >= BreakpointXl
    };

    /**
     * @brief 根据宽度判定档位
     */
    Tier TierForWidth(int width);

    /**
     * @brief 计算主窗口在指定屏幕尺寸下的最佳尺寸
     */
    QSize ComputeWindowSize(const QSize& screen);

    /**
     * @brief 缩放控件尺寸（按 dpi 缩放系数）
     */
    int Scale(int value, double scaleFactor);

    /**
     * @brief 按当前屏幕尺寸挑选左侧面板宽度
     */
    int LeftPanelWidthFor(int screenWidth);
}
