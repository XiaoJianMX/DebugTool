/**
 * @file crchelper.h
 * @brief 校验算法辅助（CRC16-MODBUS / CRC16-CCITT / Checksum8）
 */

#pragma once

#include <QByteArray>

/**
 * @class CrcHelper
 * @brief 不可实例化的校验算法工具
 */
class CrcHelper
{
public:
    /** @brief 禁止实例化 */
    CrcHelper() = delete;

    /**
     * @brief CRC16-MODBUS 校验
     * @param data 原始数据
     * @return 16 位 CRC 值
     */
    static quint16 Crc16Modbus(const QByteArray& data);

    /**
     * @brief CRC16-CCITT 校验
     * @param data 原始数据
     * @return 16 位 CRC 值
     */
    static quint16 Crc16Ccitt(const QByteArray& data);

    /**
     * @brief 8 位累加和校验
     * @param data 原始数据
     * @return 单字节校验值
     */
    static quint8 Checksum8(const QByteArray& data);

    /**
     * @brief 计算 CRC16-MODBUS 并以小端序追加到数据末尾
     */
    static QByteArray AppendCrc16Modbus(const QByteArray& data);

    /**
     * @brief 计算 Checksum8 并追加到数据末尾
     */
    static QByteArray AppendChecksum8(const QByteArray& data);
};
