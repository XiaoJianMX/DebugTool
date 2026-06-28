/**
 * @file formrow.h
 * @brief 表单行：标签 + 字段 + 可选提示
 */

#pragma once

#include <QWidget>
#include <QString>

class QLabel;
class QHBoxLayout;
class QVBoxLayout;

/**
 * @class FormRow
 * @brief 横向布局的表单项容器
 *
 * 内部使用两层布局：外层水平（Label + Field），可选下层水平放置 Hint。
 */
class FormRow : public QWidget
{
    Q_OBJECT

public:
    explicit FormRow(QWidget* parent = nullptr);
    ~FormRow() override = default;

    /**
     * @brief 设置标签文字
     */
    void SetLabel(const QString& text);

    /**
     * @brief 把字段控件挂到本行
     */
    void SetField(QWidget* field);

    /**
     * @brief 设置提示文字（字段下方弱化文字）
     */
    void SetHint(const QString& hint);

private:
    QLabel* m_label = nullptr;
    QLabel* m_hint = nullptr;
    QHBoxLayout* m_mainLayout = nullptr;
    QVBoxLayout* m_fieldLayout = nullptr;
    QWidget* m_fieldContainer = nullptr;
};
