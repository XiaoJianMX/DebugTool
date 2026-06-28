/**
 * @file shortcutmanager.h
 * @brief 快捷键集中注册与分发
 */

#pragma once

#include <QObject>
#include <QHash>
#include <QShortcut>

/**
 * @class ShortcutManager
 * @brief 全局快捷键管理器（单例）
 *
 * 用法：
 * @code
 *     auto* sc = new QShortcut(QKeySequence("Ctrl+Enter"), parent);
 *     ShortcutManager::Instance()->RegisterShortcut("SendNow", sc);
 *     // 之后只需监听 SigShortcutTriggered(QString) 信号
 * @endcode
 */
class ShortcutManager : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 获取单例
     */
    static ShortcutManager* Instance();

    /**
     * @brief 注册一个快捷键
     * @param id       业务标识（用于接收 SigShortcutTriggered 时区分）
     * @param shortcut QShortcut 指针（生命周期由调用方管理）
     */
    void RegisterShortcut(const QString& id, QShortcut* shortcut);

    /**
     * @brief 根据 id 获取已注册的 QShortcut
     * @return 未找到返回 nullptr
     */
    QShortcut* GetShortcut(const QString& id) const;

signals:
    /**
     * @brief 任意已注册快捷键被触发
     * @param id 注册时使用的业务标识
     */
    void SigShortcutTriggered(const QString& id);

private:
    /** @brief 私有构造 */
    explicit ShortcutManager(QObject* parent = nullptr);
    /** @brief 析构 */
    ~ShortcutManager() override;

    /** @brief id -> QShortcut* 的映射表 */
    QHash<QString, QShortcut*> m_shortcuts;
};
