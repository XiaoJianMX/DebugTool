/**
 * @file main.cpp
 * @brief 应用入口
 *
 * - 设置应用元数据（影响 QSettings 路径）
 * - 在创建 MainWindow 之前加载并应用主题，避免出现无样式闪烁
 */

#include "mainwindow.h"

#include <QApplication>
#include <QFont>

#include <widgets/theme/thememanager.h>

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName(QStringLiteral("DebugAssistant"));
    a.setOrganizationName(QStringLiteral("DebugAssistant"));

    // 默认字体：避免某些 Windows 上出现 fallback 抖动
    QFont defaultFont(QStringLiteral("Segoe UI"), 9);
    a.setFont(defaultFont);

    // 加载并应用主题
    ThemeManager::Instance()->LoadMode();
    ThemeManager::Instance()->ApplyTo(&a);

    MainWindow w;
    w.show();
    return a.exec();
}
