/**
 * @file shortcutmanager.cpp
 * @brief ShortcutManager 实现
 */

#include "shortcutmanager.h"

/**
 * @brief 静态单例
 */
ShortcutManager* ShortcutManager::Instance()
{
    static ShortcutManager instance;
    return &instance;
}

/**
 * @brief 构造
 */
ShortcutManager::ShortcutManager(QObject* parent)
    : QObject(parent)
{
}

/**
 * @brief 析构
 */
ShortcutManager::~ShortcutManager()
{
}

/**
 * @brief 注册快捷键并连接到统一触发信号
 */
void ShortcutManager::RegisterShortcut(const QString& id, QShortcut* shortcut)
{
    if (shortcut == nullptr)
    {
        return;
    }
    m_shortcuts.insert(id, shortcut);
    connect(shortcut, &QShortcut::activated, this, [this, id]() {
        emit SigShortcutTriggered(id);
    });
}

/**
 * @brief 按 id 查找 QShortcut
 */
QShortcut* ShortcutManager::GetShortcut(const QString& id) const
{
    return m_shortcuts.value(id, nullptr);
}
