/**
 * @file configmanager.h
 * @brief 基于 QSettings 的应用配置持久化
 */

#pragma once

#include <QObject>
#include <QVariantMap>
#include <QSettings>

/**
 * @class ConfigManager
 * @brief 全局配置管理器（单例）
 *
 * 内部使用 QSettings(Ini, UserScope)，存储路径：
 * - Windows：%APPDATA%/DebugAssistant/DebugAssistant.ini
 * - Linux：~/.config/DebugAssistant/DebugAssistant.ini
 * - macOS：~/Library/Preferences/com.DebugAssistant.DebugAssistant.plist
 */
class ConfigManager : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 获取单例
     */
    static ConfigManager* Instance();

    /**
     * @brief 读取单条配置
     * @param key          配置键
     * @param defaultValue 未找到时返回的默认值
     */
    QVariant GetValue(const QString& key, const QVariant& defaultValue = QVariant()) const;

    /**
     * @brief 写入单条配置（不会立即落盘，需调用 Sync）
     */
    void SetValue(const QString& key, const QVariant& value);

    /**
     * @brief 批量保存一组配置
     * @param group  分组名
     * @param values 键值对
     */
    void SaveGroup(const QString& group, const QVariantMap& values);

    /**
     * @brief 读取一组配置
     * @param group 分组名
     * @return 该分组下所有键值对，不存在则返回空 Map
     */
    QVariantMap LoadGroup(const QString& group) const;

    /**
     * @brief 立即将内存中的修改写盘
     */
    void Sync();

private:
    /** @brief 私有构造 */
    explicit ConfigManager(QObject* parent = nullptr);
    /** @brief 析构 */
    ~ConfigManager() override;

    /** @brief QSettings 实例，由本对象拥有 */
    QSettings* m_settings = nullptr;
};
