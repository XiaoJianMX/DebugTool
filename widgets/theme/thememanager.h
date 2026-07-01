/**
 * @file thememanager.h
 * @brief 主题管理器：负责模式切换、QSS 拼装与全局应用
 */

#pragma once

#include "themedefines.h"

#include <QObject>
#include <QString>

class QApplication;
class QObject;

/**
 * @class ThemeManager
 * @brief 全局主题管理器（单例）
 *
 * 职责：
 * - 维护当前主题模式（Light/Dark）。
 * - 根据当前模式从 ThemeStyles 生成完整 QSS 并应用到 QApplication。
 * - 在主题变更时广播 SigThemeChanged，所有关心主题的组件可刷新自身。
 *
 * 使用：
 * @code
 *     ThemeManager::Instance()->ApplyTo(qApp);
 *     ThemeManager::Instance()->SetMode(ThemeDefines::Mode::Dark);
 * @endcode
 */
class ThemeManager : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 获取单例
     */
    static ThemeManager* Instance();

    /**
     * @brief 应用当前主题到指定 QApplication
     *
     * 参数类型取 QObject* 而非 QApplication*，避免调用方必须先 include
     * <QApplication> 才能使用 qApp（qApp 可能是 QGuiApplication*）。
     * 内部使用 qobject_cast 安全向下转型。
     *
     * @param app 目标应用对象指针（通常传 qApp）
     */
    void ApplyTo(QObject* app);

    /**
     * @brief 切换主题模式并立即生效
     * @param mode 新模式
     */
    void SetMode(ThemeDefines::Mode mode);

    /**
     * @brief 切换模式（在 Light/Dark 之间往返）
     */
    void ToggleMode();

    /**
     * @brief 获取当前模式
     */
    ThemeDefines::Mode GetMode() const;

    /**
     * @brief 仅生成 QSS 文本而不应用
     */
    QString BuildStyleSheet() const;

    /**
     * @brief 加载并合并所有 .qss 文件（global + 各控件），按当前主题做 token 替换
     *
     * .qss 文件位于 qss/ 目录，可被 SetStyleSheetRoot 覆盖。
     * 占位符 {{KEY}} 由 ThemeDefines::ApplyTokens 替换。
     */
    void SetStyleSheetRoot(const QString& rootDir);
    QString GetStyleSheetRoot() const;

    /**
     * @brief 持久化当前模式到 QSettings
     */
    void SaveMode() const;

    /**
     * @brief 从 QSettings 读取上次保存的模式
     */
    void LoadMode();

signals:
    /**
     * @brief 主题已切换
     * @param mode 新模式
     */
    void SigThemeChanged(ThemeDefines::Mode mode);

private:
    explicit ThemeManager(QObject* parent = nullptr);
    ~ThemeManager() override;

    ThemeDefines::Mode m_mode = ThemeDefines::Mode::Light;
    /** @brief qss 根目录 */
    QString m_qssRoot;
};
