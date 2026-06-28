/**
 * @file timehelper.h
 * @brief 时间格式化辅助
 */

#pragma once

#include <QString>

/**
 * @class TimeHelper
 * @brief 不可实例化的时间工具类
 */
class TimeHelper
{
public:
    /** @brief 禁止实例化 */
    TimeHelper() = delete;

    /**
     * @brief 获取秒级时间戳字符串
     * @return 形如 "2026-06-28 21:00:00" 的字符串
     */
    static QString GetCurrentTimeStamp();

    /**
     * @brief 获取毫秒级时间戳字符串
     * @return 形如 "2026-06-28 21:00:00.123" 的字符串
     */
    static QString GetCurrentTimeStampMs();

    /**
     * @brief 把毫秒时长格式化为可读字符串
     * @param ms 毫秒数（小于 0 时按 0 处理）
     * @return 自适应单位的字符串，例如 "520 ms" / "3.2 s" / "1 min 5 s"
     */
    static QString FormatDuration(qint64 ms);
};
