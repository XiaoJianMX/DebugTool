/**
 * @file icommunication.h
 * @brief 统一通信接口定义
 *
 * 所有通信协议（TCP Server/Client、UDP、Serial、MQTT、Modbus）
 * 均需实现本接口，由 CommunicationManager 统一调度。
 */

#pragma once

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QVariantMap>

/**
 * @class ICommunication
 * @brief 通信协议抽象基类
 *
 * 职责：
 * - 规定协议实现的最小行为集合（Open/Close/SendData/GetState/GetTypeName）。
 * - 定义统一的异步事件信号，UI 层只关心这些信号而不必关心协议细节。
 *
 * 线程模型：
 * - 推荐在调用方所在线程创建；如需高吞吐，可将派生对象 moveToThread 到工作线程。
 *
 * @note 派生类在 Open 成功时需发射 SigStateChanged(State::Connected)；
 *       失败时发射 SigStateChanged(State::Error) 并附 SigErrorOccurred 描述。
 */
class ICommunication : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 连接状态枚举
     */
    enum class State
    {
        Disconnected,    ///< 未连接/已断开
        Connecting,      ///< 连接建立中
        Connected,       ///< 已建立连接
        Error            ///< 协议层发生错误
    };

    /**
     * @brief 构造一个通信基类实例
     * @param parent 父对象，用于 Qt 对象树内存管理
     */
    explicit ICommunication(QObject* parent = nullptr) : QObject(parent) {}

    /**
     * @brief 虚析构
     */
    ~ICommunication() override = default;

    /**
     * @brief 建立通信连接
     * @param config 协议相关配置（端口、地址、串口参数等），键值集合
     * @return true 启动成功；false 启动失败，失败信息通过 SigErrorOccurred 报告
     */
    virtual bool Open(const QVariantMap& config) = 0;

    /**
     * @brief 关闭当前连接并释放资源
     */
    virtual void Close() = 0;

    /**
     * @brief 发送一段原始数据
     * @param data 待发送字节流
     * @return true 已成功写入底层发送缓冲；false 发送失败，错误通过 SigErrorOccurred 报告
     */
    virtual bool SendData(const QByteArray& data) = 0;

    /**
     * @brief 获取当前连接状态
     * @return 状态枚举值
     */
    virtual State GetState() const = 0;

    /**
     * @brief 获取协议显示名（用于 UI 下拉、日志标签等）
     * @return 协议类型字符串，例如 "TCP Server"
     */
    virtual QString GetTypeName() const = 0;

signals:
    /**
     * @brief 收到数据信号
     * @param data    原始字节流
     * @param fromInfo 数据来源描述（如 "192.168.1.12:52301"）
     */
    void SigDataReceived(const QByteArray& data, const QString& fromInfo);

    /**
     * @brief 状态变化信号
     * @param state 新状态
     */
    void SigStateChanged(ICommunication::State state);

    /**
     * @brief 错误发生信号
     * @param errorMsg 人类可读的错误描述
     */
    void SigErrorOccurred(const QString& errorMsg);

    /**
     * @brief 发送完成信号（仅用于触发计数）
     * @param bytes 本次成功发送的字节数
     */
    void SigBytesSent(qint64 bytes);
};
