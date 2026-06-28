/**
 * @file thememanager.cpp
 * @brief ThemeManager 实现
 */

#include "thememanager.h"
#include "themestyles.h"
#include "themedefines.h"

#include <QApplication>
#include <QMainWindow>
#include <QSettings>
#include <QStatusBar>
#include <QStyle>

ThemeManager* ThemeManager::Instance()
{
    static ThemeManager instance;
    return &instance;
}

ThemeManager::ThemeManager(QObject* parent)
    : QObject(parent)
{
}

ThemeManager::~ThemeManager()
{
}

/**
 * @brief 立即应用当前主题到 QApplication
 *
 * - 用 qobject_cast 安全转型：QApplication 实际存在时 setStyleSheet
 * - 若传入的是非 QApplication（例如 QCoreApplication 或 QGuiApplication），
 *   跳过 setStyleSheet，但仍广播 SigThemeChanged 让关心主题的组件自行刷新
 */
void ThemeManager::ApplyTo(QObject* app)
{
    if (app != nullptr)
    {
        if (auto* qapp = qobject_cast<QApplication*>(app))
        {
            qapp->setStyleSheet(BuildStyleSheet());
        }
    }
    emit SigThemeChanged(m_mode);
}

/**
 * @brief 切换主题模式
 */
void ThemeManager::SetMode(ThemeDefines::Mode mode)
{
    if (m_mode == mode)
    {
        return;
    }
    m_mode = mode;
    ThemeDefines::SetModeInternal(mode);
    SaveMode();
    if (qApp != nullptr)
    {
        ApplyTo(qApp);
        // 对所有顶层窗口重 polish，确保 QMenuBar/QMenu 在 Windows 默认渲染下也能跟随主题。
        for (QWidget* w : qApp->topLevelWidgets())
        {
            if (w == nullptr) continue;
            QStyle* st = w->style();
            st->unpolish(w);
            st->polish(w);
            if (auto* mw = qobject_cast<QMainWindow*>(w))
            {
                if (mw->menuWidget() != nullptr)
                {
                    st->unpolish(mw->menuWidget());
                    st->polish(mw->menuWidget());
                }
                if (mw->statusBar() != nullptr)
                {
                    // 显式转 QWidget*，避免模板/重载解析问题
                    QStatusBar* sb = mw->statusBar();
                    st->unpolish(static_cast<QWidget*>(sb));
                    st->polish(static_cast<QWidget*>(sb));
                }
            }
            w->update();
        }
    }
    emit SigThemeChanged(m_mode);
}

/**
 * @brief 在两种模式之间往返
 */
void ThemeManager::ToggleMode()
{
    SetMode(m_mode == ThemeDefines::Mode::Light ? ThemeDefines::Mode::Dark
                                                : ThemeDefines::Mode::Light);
}

/**
 * @brief 获取当前模式
 */
ThemeDefines::Mode ThemeManager::GetMode() const
{
    return m_mode;
}

/**
 * @brief 拼装完整 QSS
 */
QString ThemeManager::BuildStyleSheet() const
{
    return ThemeStyles::BuildGlobalQss(m_mode);
}

/**
 * @brief 保存模式到 QSettings
 */
void ThemeManager::SaveMode() const
{
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                       QStringLiteral("DebugAssistant"),
                       QStringLiteral("DebugAssistant"));
    settings.setValue(QStringLiteral("ui/theme_mode"),
                      static_cast<int>(m_mode));
}

/**
 * @brief 读取上次保存的模式
 */
void ThemeManager::LoadMode()
{
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                       QStringLiteral("DebugAssistant"),
                       QStringLiteral("DebugAssistant"));
    const int mode = settings.value(QStringLiteral("ui/theme_mode"),
                                    static_cast<int>(ThemeDefines::Mode::Light)).toInt();
    m_mode = (mode == static_cast<int>(ThemeDefines::Mode::Dark))
                 ? ThemeDefines::Mode::Dark
                 : ThemeDefines::Mode::Light;
    ThemeDefines::SetModeInternal(m_mode);
}
