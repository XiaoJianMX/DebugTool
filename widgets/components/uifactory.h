/**
 * @file uifactory.h
 * @brief 统一组件创建工厂
 *
 * 所有页面创建控件时统一走本工厂，确保：
 * - 默认属性（focus policy、size policy、accessible name）一致
 * - 默认 size variant、variant（primary / ghost / danger）走 objectName 或 dynamic property
 * - 集中设置 min-height 适配 dpi 缩放
 *
 * 主题切换时如果未来想统一刷新所有控件，可在本工厂加 applyTheme(QWidget*)。
 */

#pragma once

#include "widgets/theme/themedefines.h"

#include <QString>

class QPushButton;
class QLineEdit;
class QPlainTextEdit;
class QComboBox;
class QLabel;
class QGroupBox;
class QCheckBox;
class QRadioButton;
class QSpinBox;
class QWidget;

namespace UiFactory
{
    /**
     * @brief 按钮变体
     */
    enum class ButtonVariant
    {
        Default,    ///< 次要按钮
        Primary,    ///< 主色行动按钮
        Danger,     ///< 危险操作
        Ghost       ///< 透明背景
    };

    /**
     * @brief 创建一个标准按钮
     * @param text     显示文字
     * @param parent   父对象
     * @param variant  视觉变体
     * @param size     尺寸变体
     */
    QPushButton* CreateButton(const QString& text,
                              QWidget* parent = nullptr,
                              ButtonVariant variant = ButtonVariant::Default,
                              ThemeDefines::Size size = ThemeDefines::Size::Md);

    /**
     * @brief 创建输入框
     */
    QLineEdit* CreateLineEdit(const QString& placeholder,
                              QWidget* parent = nullptr,
                              ThemeDefines::Size size = ThemeDefines::Size::Md);

    /**
     * @brief 创建多行输入框
     */
    QPlainTextEdit* CreatePlainTextEdit(const QString& placeholder,
                                        QWidget* parent = nullptr);

    /**
     * @brief 创建下拉框
     */
    QComboBox* CreateComboBox(QWidget* parent = nullptr,
                              ThemeDefines::Size size = ThemeDefines::Size::Md);

    /**
     * @brief 创建带 role 的标签
     * @param role 可选值："caption"（弱化）/ "muted"（更弱）
     */
    QLabel* CreateLabel(const QString& text, QWidget* parent = nullptr,
                        const QString& role = QString());

    /**
     * @brief 创建分组框
     */
    QGroupBox* CreateGroupBox(const QString& title, QWidget* parent = nullptr);

    /**
     * @brief 创建复选框
     */
    QCheckBox* CreateCheckBox(const QString& text, QWidget* parent = nullptr);

    /**
     * @brief 创建单选框
     */
    QRadioButton* CreateRadioButton(const QString& text, QWidget* parent = nullptr);

    /**
     * @brief 创建数字输入
     */
    QSpinBox* CreateSpinBox(QWidget* parent = nullptr);

    /**
     * @brief 把 variant 字符串写入控件 dynamic property，
     * 供 QSS 选择器（如 [variant="primary"]）使用
     */
    void ApplyButtonVariant(QPushButton* btn, ButtonVariant variant);

    /**
     * @brief 把 size 字符串写入控件 dynamic property
     */
    void ApplySize(QWidget* w, ThemeDefines::Size size);
}
