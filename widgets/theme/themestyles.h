/**
 * @file themestyles.h
 * @brief 主题样式表生成器
 *
 * 不持有任何状态：传入模式，返回对应主题的完整 QSS 字符串。
 * 这样主题切换是纯函数行为，便于测试和扩展新主题。
 */

#pragma once

#include "themedefines.h"

#include <QString>

namespace ThemeStyles
{
    /**
     * @brief 拼装当前主题的全局 QSS
     * @param mode 主题模式
     * @return 完整 QSS 字符串
     */
    QString BuildGlobalQss(ThemeDefines::Mode mode);

    /**
     * @brief 拼装日志区专用 QSS（区别于普通表面，深色底浅色字）
     */
    QString BuildLogQss(ThemeDefines::Mode mode);
}
