/**
 * @file crchelper.cpp
 * @brief CrcHelper 实现
 */

#include "crchelper.h"

/**
 * @brief CRC16-MODBUS（多项式 0xA001）
 *
 * 初始值 0xFFFF，逐字节异或后再做 8 次右移。
 * 返回值已按 MODBUS 协议习惯（小端）排列——低字节在前。
 */
quint16 CrcHelper::Crc16Modbus(const QByteArray& data)
{
    quint16 crc = 0xFFFF;
    for (int i = 0; i < data.size(); ++i)
    {
        crc ^= static_cast<quint8>(data.at(i));
        for (int j = 0; j < 8; ++j)
        {
            if (crc & 0x0001)
            {
                crc >>= 1;
                crc ^= 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }
    return crc;
}

/**
 * @brief CRC16-CCITT（多项式 0x1021）
 *
 * 初始值 0xFFFF，逐字节异或到高字节后做 8 次左移。
 */
quint16 CrcHelper::Crc16Ccitt(const QByteArray& data)
{
    quint16 crc = 0xFFFF;
    for (int i = 0; i < data.size(); ++i)
    {
        crc ^= static_cast<quint8>(data.at(i)) << 8;
        for (int j = 0; j < 8; ++j)
        {
            if (crc & 0x8000)
            {
                crc = (crc << 1) ^ 0x1021;
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc;
}

/**
 * @brief 8 位累加和校验（取反 + 1）
 */
quint8 CrcHelper::Checksum8(const QByteArray& data)
{
    quint8 sum = 0;
    for (int i = 0; i < data.size(); ++i)
    {
        sum += static_cast<quint8>(data.at(i));
    }
    return static_cast<quint8>(0x100 - sum);
}

/**
 * @brief 追加 CRC16-MODBUS（小端序：低字节在前）
 */
QByteArray CrcHelper::AppendCrc16Modbus(const QByteArray& data)
{
    const quint16 crc = Crc16Modbus(data);
    QByteArray result = data;
    result.append(static_cast<char>(crc & 0xFF));
    result.append(static_cast<char>((crc >> 8) & 0xFF));
    return result;
}

/**
 * @brief 追加 Checksum8
 */
QByteArray CrcHelper::AppendChecksum8(const QByteArray& data)
{
    QByteArray result = data;
    result.append(static_cast<char>(Checksum8(data)));
    return result;
}
