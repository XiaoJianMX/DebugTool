/**
 * @file responsiveutils.cpp
 * @brief 响应式工具实现
 */

#include "responsiveutils.h"
#include "themedefines.h"

namespace ResponsiveUtils
{
    Tier TierForWidth(int width)
    {
        if (width >= ThemeDefines::BreakpointXl()) return Tier::XLarge;
        if (width >= ThemeDefines::BreakpointLg()) return Tier::Large;
        if (width >= ThemeDefines::BreakpointMd()) return Tier::Medium;
        return Tier::Compact;
    }

    QSize ComputeWindowSize(const QSize& screen)
    {
        // 永远不超过屏幕的 80%，不低于最小可用尺寸
        const int maxW = static_cast<int>(screen.width()  * 0.8);
        const int maxH = static_cast<int>(screen.height() * 0.8);
        const int w = qMin(maxW, ThemeDefines::WindowDefaultWidth());
        const int h = qMin(maxH, ThemeDefines::WindowDefaultHeight());
        return QSize(qMax(w, 800), qMax(h, 480));
    }

    int Scale(int value, double scaleFactor)
    {
        return static_cast<int>(value * scaleFactor);
    }

    int LeftPanelWidthFor(int screenWidth)
    {
        const Tier tier = TierForWidth(screenWidth);
        switch (tier)
        {
            case Tier::XLarge: return ThemeDefines::LeftPanelWidth() + 40;
            case Tier::Large:  return ThemeDefines::LeftPanelWidth() + 20;
            case Tier::Medium: return ThemeDefines::LeftPanelWidth();
            case Tier::Compact:
            default:           return qMax(260, ThemeDefines::LeftPanelWidth() - 40);
        }
    }
}
