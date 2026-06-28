/**
 * @file loghandler.cpp
 * @brief LogHandler 实现
 */

#include "loghandler.h"
#include "dataformatter.h"
#include "utils/timehelper.h"

/**
 * @brief 静态单例
 */
LogHandler* LogHandler::Instance()
{
    static LogHandler instance;
    return &instance;
}

/**
 * @brief 构造
 */
LogHandler::LogHandler(QObject* parent)
    : QObject(parent)
{
}

/**
 * @brief 析构
 */
LogHandler::~LogHandler()
{
}

/**
 * @brief 输出系统日志
 *
 * 自动添加时间戳和级别前缀，例如：
 * @code
 * [2026-06-28 21:00:00] [INFO] 调试助手已启动
 * @endcode
 */
void LogHandler::Log(const QString& message, LogLevel level)
{
    const QString timestamp = TimeHelper::GetCurrentTimeStamp();
    const QString levelStr = (level == LogLevel::Error) ? QStringLiteral("ERROR")
                           : (level == LogLevel::Warning) ? QStringLiteral("WARN")
                           : QStringLiteral("INFO");
    const QString formatted = QStringLiteral("[%1] [%2] %3").arg(timestamp, levelStr, message);
    emit SigLogAppended(formatted, static_cast<int>(level));
}

/**
 * @brief 输出一条接收日志（由 DataFormatter 格式化）
 */
void LogHandler::LogRecv(const QByteArray& data, const QString& fromInfo)
{
    emit SigRecvAppended(DataFormatter::FormatReceiveLog(data, fromInfo, false));
}

/**
 * @brief 输出一条发送日志（由 DataFormatter 格式化）
 */
void LogHandler::LogSend(const QByteArray& data, const QString& targetInfo)
{
    emit SigSendAppended(DataFormatter::FormatSendLog(data, targetInfo, false));
}
