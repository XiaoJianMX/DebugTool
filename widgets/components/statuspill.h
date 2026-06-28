/**
 * @file statuspill.h
 * @brief 状态标签（连接/断开/错误/等待）
 */

#pragma once

#include <QWidget>
#include <QString>

class QLabel;

/**
 * @class StatusPill
 * @brief 圆角小色块 + 文字，用于表示连接状态等。
 */
class StatusPill : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 状态类型
     */
    enum class Kind
    {
        Neutral,    ///< 灰
        Success,    ///< 绿
        Warning,    ///< 黄
        Danger,     ///< 红
        Info        ///< 蓝
    };

    explicit StatusPill(QWidget* parent = nullptr);
    ~StatusPill() override = default;

    /**
     * @brief 设置状态文字与颜色类型
     */
    void SetKind(Kind kind);
    void SetText(const QString& text);

private:
    QLabel* m_label = nullptr;
    Kind m_kind = Kind::Neutral;
};
