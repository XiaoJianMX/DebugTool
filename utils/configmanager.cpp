/**
 * @file configmanager.cpp
 * @brief ConfigManager 实现
 */

#include "configmanager.h"

#include <QCoreApplication>

/**
 * @brief 静态单例
 */
ConfigManager* ConfigManager::Instance()
{
    static ConfigManager instance;
    return &instance;
}

/**
 * @brief 构造时创建 QSettings(Ini, UserScope)
 */
ConfigManager::ConfigManager(QObject* parent)
    : QObject(parent)
    , m_settings(new QSettings(QSettings::IniFormat, QSettings::UserScope,
                               QStringLiteral("DebugAssistant"),
                               QStringLiteral("DebugAssistant"), this))
{
}

/**
 * @brief 析构
 */
ConfigManager::~ConfigManager()
{
}

/**
 * @brief 读取单条配置
 */
QVariant ConfigManager::GetValue(const QString& key, const QVariant& defaultValue) const
{
    return m_settings->value(key, defaultValue);
}

/**
 * @brief 写入单条配置
 */
void ConfigManager::SetValue(const QString& key, const QVariant& value)
{
    m_settings->setValue(key, value);
}

/**
 * @brief 批量保存一组配置（通过 beginGroup/endGroup 限定作用域）
 */
void ConfigManager::SaveGroup(const QString& group, const QVariantMap& values)
{
    m_settings->beginGroup(group);
    for (auto it = values.constBegin(); it != values.constEnd(); ++it)
    {
        m_settings->setValue(it.key(), it.value());
    }
    m_settings->endGroup();
}

/**
 * @brief 读取一组配置
 *
 * QSettings 没有 const 版本的 beginGroup，所以需要 const_cast 转换。
 */
QVariantMap ConfigManager::LoadGroup(const QString& group) const
{
    QVariantMap result;
    QSettings& settings = *const_cast<QSettings*>(m_settings);
    settings.beginGroup(group);
    const QStringList keys = settings.childKeys();
    for (const QString& key : keys)
    {
        result.insert(key, settings.value(key));
    }
    settings.endGroup();
    return result;
}

/**
 * @brief 立即落盘
 */
void ConfigManager::Sync()
{
    m_settings->sync();
}
