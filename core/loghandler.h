/**
 * @file loghandler.h
 * @brief 统一日志入口：负责系统日志和收发日志的格式化分发
 */

#pragma once

#include <QObject>
#include <QString>
#include <QByteArray>

/**
 * @class LogHandler
 * @brief 集中式日志分发器（单例）
 *
 * 职责：
 * - 提供系统日志（Info/Warn/Error）和收发日志的统一格式化入口。
 * - 通过信号把日志文本投递给 UI 层（LogDisplay）。
 * - 后续可在此统一扩展日志落盘、远程上报等能力。
 */
class LogHandler : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 日志级别
     */
    enum class LogLevel
    {
        Info,    ///< 普通信息
        Warning, ///< 警告
        Error    ///< 错误
    };

    /**
     * @brief 获取单例
     */
    static LogHandler* Instance();

    /**
     * @brief 输出一条系统日志
     * @param message 日志正文
     * @param level   级别，默认 Info
     */
    void Log(const QString& message, LogLevel level = LogLevel::Info);

    /**
     * @brief 输出一条接收日志（默认 ASCII 格式）
     * @param data     原始字节
     * @param fromInfo 来源描述
     */
    void LogRecv(const QByteArray& data, const QString& fromInfo);

    /**
     * @brief 输出一条发送日志（默认 ASCII 格式）
     * @param data       原始字节
     * @param targetInfo 目标描述
     */
    void LogSend(const QByteArray& data, const QString& targetInfo);

signals:
    /**
     * @brief 系统日志追加信号
     * @param text  完整格式化后的单行日志
     * @param level LogLevel 枚举值（int）
     */
    void SigLogAppended(const QString& text, int level);

    /** @brief 接收日志（已含时间戳/方向/来源） */
    void SigRecvAppended(const QString& formatted);

    /** @brief 发送日志（已含时间戳/方向/目标） */
    void SigSendAppended(const QString& formatted);

private:
    /** @brief 私有构造 */
    explicit LogHandler(QObject* parent = nullptr);
    /** @brief 析构 */
    ~LogHandler() override;
};
