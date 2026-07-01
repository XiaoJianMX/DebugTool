/**
 * @file thememanager.cpp
 * @brief ThemeManager 实现（基于独立 .qss 文件）
 */

#include "thememanager.h"
#include "themestyles.h"
#include "themedefines.h"

#include <QApplication>
#include <QComboBox>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QMainWindow>
#include <QSettings>
#include <QStatusBar>
#include <QStyle>
#include <QTextStream>

namespace
{
    /**
     * @brief 对所有 QComboBox 实例重新 polish 并显式应用 down-arrow 子样式，
     *        强制其重新解析 image: url(...) 中的图标资源。
     *
     * QApplication 层面的 setStyleSheet 不会自动重新加载 sub-control 的 image，
     * 必须遍历实例并触发 unpolish/polish，再叠加一层本地样式覆盖。
     */
    void RefreshComboBoxArrows(QApplication* qapp)
    {
        if (qapp == nullptr) return;

        // 取出当前主题下的图标路径，重新组装 down-arrow 子样式。
        const ThemeDefines::QStringMap tokens = ThemeDefines::ExportTokens();
        const QString arrowImage = tokens.value(QStringLiteral("PulldownIcon"));
        if (arrowImage.isEmpty()) return;

        const QString subStyle = QStringLiteral(
            "QComboBox::down-arrow {"
            "  image: url(%1);"
            "  width: 14px;"
            "  height: 14px;"
            "  padding: 0;"
            "  margin: 0;"
            "}"
        ).arg(arrowImage);

        for (QWidget* w : qapp->allWidgets())
        {
            auto* combo = qobject_cast<QComboBox*>(w);
            if (combo == nullptr) continue;
            // 先重 polish，让 sub-control 走一遍解析
            QStyle* st = combo->style();
            st->unpolish(combo);
            st->polish(combo);
            // 叠加一层本控件样式，确保 image 被替换为当前主题对应的资源
            combo->setStyleSheet(subStyle);
            combo->update();
        }
    }
}

ThemeManager* ThemeManager::Instance()
{
    static ThemeManager instance;
    return &instance;
}

ThemeManager::ThemeManager(QObject* parent)
    : QObject(parent)
{
    // 默认 qss 根目录：可执行文件同级 qss/
    m_qssRoot = QApplication::applicationDirPath() + QStringLiteral("/qss");
}

ThemeManager::~ThemeManager()
{
}

/**
 * @brief 立即应用当前主题到 QApplication
 *
 * 加载顺序：global.qss（内置控件）→ 各控件 #objectName 样式表 → 拼接。
 *
 * 注意：QComboBox::down-arrow { image: url(...) } 是按 widget 实例缓存的，
 * 仅在 qApp 层面替换样式表字符串，已创建的 QComboBox 不会重新解析 image。
 * 这里在重新 setStyleSheet 之后，对所有 ComboBox 显式刷新一次，
 * 确保切换主题时图标能立即跟着变。
 */
void ThemeManager::ApplyTo(QObject* app)
{
    if (app == nullptr)
    {
        return;
    }
    if (auto* qapp = qobject_cast<QApplication*>(app))
    {
        qapp->setStyleSheet(BuildStyleSheet());
        RefreshComboBoxArrows(qapp);
    }
    emit SigThemeChanged(m_mode);
}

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
        // 强制 unpolish/polish，让 QMenuBar/QStatusBar 等跟随主题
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
                    QWidget* sb = static_cast<QWidget*>(mw->statusBar());
                    if (sb != nullptr)
                    {
                        st->unpolish(sb);
                        st->polish(sb);
                    }
                }
            }
            w->update();
        }
    }
    emit SigThemeChanged(m_mode);
}

void ThemeManager::ToggleMode()
{
    SetMode(m_mode == ThemeDefines::Mode::Light ? ThemeDefines::Mode::Dark
                                                : ThemeDefines::Mode::Light);
}

ThemeDefines::Mode ThemeManager::GetMode() const
{
    return m_mode;
}

/**
 * @brief 拼装完整 QSS：合并所有 .qss，做 token 替换
 */
QString ThemeManager::BuildStyleSheet() const
{
    const ThemeDefines::QStringMap tokens = ThemeDefines::ExportTokens();
    const QStringList files = {
        QStringLiteral("global.qss"),
        QStringLiteral("mainwindow.qss"),
        QStringLiteral("logdisplay.qss"),
        QStringLiteral("statuspill.qss"),
        QStringLiteral("formrow.qss"),
        QStringLiteral("tcpconfigpanel.qss"),
        QStringLiteral("udpconfigpanel.qss"),
        QStringLiteral("mqttconfigpanel.qss"),
        QStringLiteral("modbusconfigpanel.qss"),
        QStringLiteral("serialconfigpanel.qss"),
    };

    QString result;
    for (const QString& fileName : files)
    {
        const QString path = QDir(m_qssRoot).filePath(fileName);
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            qWarning() << "[ThemeManager] Missing stylesheet:" << path;
            continue;
        }
        QString content = QString::fromUtf8(f.readAll());
        f.close();
        // 占位符 {{KEY}} → 实际值
        content = ThemeDefines::ApplyTokens(content, tokens);
        if (!result.isEmpty())
        {
            result.append('\n');
        }
        result.append(content);
    }
    return result;
}

void ThemeManager::SaveMode() const
{
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                       QStringLiteral("DebugAssistant"),
                       QStringLiteral("DebugAssistant"));
    settings.setValue(QStringLiteral("ui/theme_mode"),
                      static_cast<int>(m_mode));
}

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

void ThemeManager::SetStyleSheetRoot(const QString& rootDir)
{
    m_qssRoot = rootDir;
}

QString ThemeManager::GetStyleSheetRoot() const
{
    return m_qssRoot;
}
