/**
 * @file hexhelper.cpp
 * @brief HexHelper 实现
 */

#include "hexhelper.h"

#include <QRegularExpression>

/**
 * @brief HEX 字符串转字节数组
 *
 * 预处理时会移除所有空白、逗号、分号分隔符，再按 2 字符分组转换。
 */
QByteArray HexHelper::HexStringToBytes(const QString& hexStr)
{
    QByteArray result;
    QString cleaned = hexStr;
    cleaned.remove(QRegularExpression(QStringLiteral("[\\s,;]")));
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
 * @brief 字节数组转大写 HEX 字符串
 */
QString HexHelper::BytesToHexString(const QByteArray& data, bool withSpace)
{
    QString result;
    result.reserve(data.size() * 3);
    for (int i = 0; i < data.size(); ++i)
    {
        const uchar byte = static_cast<uchar>(data.at(i));
        if (withSpace)
        {
            result.append(QStringLiteral("%1 ").arg(byte, 2, 16, QChar('0')).toUpper());
        }
        else
        {
            result.append(QStringLiteral("%1").arg(byte, 2, 16, QChar('0')).toUpper());
        }
    }
    return withSpace ? result.trimmed() : result;
}

/**
 * @brief 使用正则校验字符串是否为合法 HEX
 */
bool HexHelper::IsValidHex(const QString& hexStr)
{
    if (hexStr.isEmpty())
    {
        return false;
    }
    static const QRegularExpression rx(QStringLiteral("^[0-9A-Fa-f\\s]+$"));
    return rx.match(hexStr).hasMatch();
}

/**
 * @brief 格式化 HEX 字符串（带空格分隔）
 */
QString HexHelper::FormatHexWithSpacing(const QByteArray& data)
{
    return BytesToHexString(data, true);
}
