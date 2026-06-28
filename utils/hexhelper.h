/**
 * @file hexhelper.h
 * @brief 十六进制编码辅助
 */

#pragma once

#include <QString>
#include <QByteArray>

/**
 * @class HexHelper
 * @brief 不可实例化的 HEX 编解码工具
 */
class HexHelper
{
public:
    /** @brief 禁止实例化 */
    HexHelper() = delete;

    /**
     * @brief HEX 字符串转字节数组
     * @param hexStr 允许包含空格/逗号/分号分隔
     * @return 转换结果；输入非法时返回空数组
     */
    static QByteArray HexStringToBytes(const QString& hexStr);

    /**
     * @brief 字节数组转 HEX 字符串
     * @param data      原始字节
     * @param withSpace true 在每字节间插入空格（默认）；false 紧凑输出
     * @return 大写 HEX 字符串
     */
    static QString BytesToHexString(const QByteArray& data, bool withSpace = true);

    /**
     * @brief 校验字符串是否为合法 HEX
     * @param hexStr 待校验字符串
     * @return true 仅包含 0-9/A-F/a-f 与空白
     */
    static bool IsValidHex(const QString& hexStr);

    /**
     * @brief 把字节数组格式化为带空格的 HEX 字符串（BytesToHexString 的语义糖）
     */
    static QString FormatHexWithSpacing(const QByteArray& data);
};
