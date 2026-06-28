/**
 * @file dataformatter.cpp
 * @brief DataFormatter 实现
 */

#include "dataformatter.h"
#include "utils/timehelper.h"

#include <QStringList>

/**
 * @brief 格式化一条接收日志
 *
 * 输出示例（hexMode=false）：
 * @code
 * [2026-06-28 21:00:00] RECV ASCII/12 from 192.168.1.12 <<<
 * Hello World!
 * @endcode
 */
QString DataFormatter::FormatReceiveLog(const QByteArray& data, const QString& fromInfo, bool hexMode)
{
    const QString timestamp = TimeHelper::GetCurrentTimeStamp();
    const QString content = hexMode ? BytesToHex(data) : QString::fromUtf8(data);
    const int len = data.size();
    const QString mode = hexMode ? QStringLiteral("HEX") : QStringLiteral("ASCII");
    return QStringLiteral("[%1] RECV %2/%3 from %4 <<<\n%5\n")
        .arg(timestamp, mode).arg(len).arg(fromInfo, content);
}

/**
 * @brief 格式化一条发送日志
 */
QString DataFormatter::FormatSendLog(const QByteArray& data, const QString& targetInfo, bool hexMode)
{
    const QString timestamp = TimeHelper::GetCurrentTimeStamp();
    const QString content = hexMode ? BytesToHex(data) : QString::fromUtf8(data);
    const int len = data.size();
    const QString mode = hexMode ? QStringLiteral("HEX") : QStringLiteral("ASCII");
    return QStringLiteral("[%1] SEND %2/%3 to %4 >>>\n%5\n")
        .arg(timestamp, mode).arg(len).arg(targetInfo, content);
}

/**
 * @brief HEX 字符串转字节数组
 *
 * 容忍空格、Tab、换行等分隔符；若剩余字符数非偶数或包含非法字符则返回空数组。
 */
QByteArray DataFormatter::HexToBytes(const QString& hexStr)
{
    QByteArray result;
    QString cleaned = hexStr;
    cleaned.remove(QChar(' '));
    cleaned.remove(QChar('\n'));
    cleaned.remove(QChar('\r'));
    cleaned.remove(QChar('\t'));

    if (cleaned.size() % 2 != 0)
    {
        return result;
    }

    for (int i = 0; i < cleaned.size(); i += 2)
    {
        bool ok = false;
        const ushort byteValue = cleaned.mid(i, 2).toUShort(&ok, 16);
        if (!ok)
        {
            result.clear();
            return result;
        }
        result.append(static_cast<char>(byteValue));
    }
    return result;
}

/**
 * @brief 字节数组转大写 HEX 字符串（每字节后跟一个空格）
 */
QString DataFormatter::BytesToHex(const QByteArray& data)
{
    QString result;
    result.reserve(data.size() * 3);
    for (int i = 0; i < data.size(); ++i)
    {
        const uchar byte = static_cast<uchar>(data.at(i));
        result.append(QStringLiteral("%1 ").arg(byte, 2, 16, QChar('0')).toUpper());
    }
    return result.trimmed();
}

/**
 * @brief 解析转义字符
 *
 * 支持：
 * - \r \n \t \\ \0
 * - \xHH（两位十六进制）
 * 其他 \X 序列原样保留。
 */
QByteArray DataFormatter::ParseEscapeChars(const QString& text)
{
    QByteArray result;
    result.reserve(text.size());
    for (int i = 0; i < text.size(); ++i)
    {
        QChar ch = text.at(i);
        if (ch == QChar('\\') && i + 1 < text.size())
        {
            QChar next = text.at(i + 1);
            switch (next.unicode())
            {
                case 'r':  result.append('\r'); ++i; break;
                case 'n':  result.append('\n'); ++i; break;
                case 't':  result.append('\t'); ++i; break;
                case '\\': result.append('\\'); ++i; break;
                case '0':  result.append('\0'); ++i; break;
                case 'x':
                {
                    if (i + 3 < text.size())
                    {
                        const QString hex = text.mid(i + 2, 2);
                        bool ok = false;
                        const ushort v = hex.toUShort(&ok, 16);
                        if (ok)
                        {
                            result.append(static_cast<char>(v));
                            i += 3;
                            break;
                        }
                    }
                    result.append(ch.toLatin1());
                    break;
                }
                default:
                    result.append(ch.toLatin1());
                    break;
            }
        }
        else
        {
            result.append(ch.toLatin1());
        }
    }
    return result;
}

/**
 * @brief 追加 CRC16（占位实现，参数目前未使用）
 *
 * 完整实现将根据 algorithm 决定具体算法（MODBUS/CCITT 等），并把 CRC
 * 按小端序追加到数据尾部。
 */
QByteArray DataFormatter::AppendCrc16(const QByteArray& data, const QString& algorithm)
{
    Q_UNUSED(algorithm);
    return data;
}

/**
 * @brief 8 位累加和校验（取反 + 1）
 */
quint8 DataFormatter::CalcChecksum8(const QByteArray& data)
{
    quint8 sum = 0;
    for (int i = 0; i < data.size(); ++i)
    {
        sum += static_cast<quint8>(data.at(i));
    }
    return static_cast<quint8>(0x100 - sum);
}
