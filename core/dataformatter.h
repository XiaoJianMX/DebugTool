/**
 * @file dataformatter.h
 * @brief 数据格式化工具：日志输出、ASCII/HEX 互转、转义字符解析
 */

#pragma once

#include <QString>
#include <QByteArray>

/**
 * @class DataFormatter
 * @brief 纯静态工具类，提供收发日志与字符编码的辅助能力
 *
 * 设计为不可实例化（构造函数 delete），仅作为命名空间使用。
 */
class DataFormatter
{
public:
    /** @brief 禁止实例化 */
    DataFormatter() = delete;

    /**
     * @brief 格式化一条接收日志
     * @param data     原始字节
     * @param fromInfo 数据来源描述
     * @param hexMode  true 输出 HEX 字符串；false 输出可读 UTF-8
     * @return 含时间戳、方向、长度、内容的完整多行字符串
     */
    static QString FormatReceiveLog(const QByteArray& data, const QString& fromInfo, bool hexMode);

    /**
     * @brief 格式化一条发送日志
     * @param data       原始字节
     * @param targetInfo 发送目标描述
     * @param hexMode    true 输出 HEX 字符串
     * @return 含时间戳、方向、长度、内容的完整多行字符串
     */
    static QString FormatSendLog(const QByteArray& data, const QString& targetInfo, bool hexMode);

    /**
     * @brief HEX 字符串转字节数组
     * @param hexStr 形如 "31 32 33" 或 "313233" 的十六进制串
     * @return 转换后的字节数组；若长度非偶数或包含非法字符则返回空数组
     */
    static QByteArray HexToBytes(const QString& hexStr);

    /**
     * @brief 字节数组转 HEX 字符串（带空格分隔）
     * @param data 原始字节
     * @return 大写 HEX 字符串，例如 "31 32 33"
     */
    static QString BytesToHex(const QByteArray& data);

    /**
     * @brief 解析常见转义字符（\r \n \t \\ \0 \xHH）
     * @param text 原始输入文本
     * @return 解码后的字节数组
     */
    static QByteArray ParseEscapeChars(const QString& text);

    /**
     * @brief 在数据末尾追加 CRC16（占位接口，后续由具体算法实现）
     * @param data      待校验数据
     * @param algorithm 算法标识（"MODBUS"/"CCITT" 等）
     * @return 追加 CRC 后的字节数组
     */
    static QByteArray AppendCrc16(const QByteArray& data, const QString& algorithm);

    /**
     * @brief 计算 8 位累加和校验
     * @param data 待校验数据
     * @return 校验字节
     */
    static quint8 CalcChecksum8(const QByteArray& data);
};
