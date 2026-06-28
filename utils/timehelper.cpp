/**
 * @file timehelper.cpp
 * @brief TimeHelper 实现
 */

#include "timehelper.h"

#include <QDateTime>

/**
 * @brief 秒级时间戳
 */
QString TimeHelper::GetCurrentTimeStamp()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"));
}

/**
 * @brief 毫秒级时间戳
 */
QString TimeHelper::GetCurrentTimeStampMs()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz"));
}

/**
 * @brief 把毫秒时长格式化为可读字符串
 */
QString TimeHelper::FormatDuration(qint64 ms)
{
    if (ms < 0)
    {
        return QStringLiteral("0 ms");
    }
    if (ms < 1000)
    {
        return QStringLiteral("%1 ms").arg(ms);
    }
    const qint64 sec = ms / 1000;
    if (sec < 60)
    {
        return QStringLiteral("%1.%2 s").arg(sec).arg((ms % 1000) / 100);
    }
    return QStringLiteral("%1 min %2 s").arg(sec / 60).arg(sec % 60);
}
