/**
 * @file logdisplay.h
 * @brief 三色日志显示控件（应用主题系统后版本）
 */

#pragma once

#include <QWidget>
#include <QTextEdit>
#include <QColor>

class QCheckBox;
class QPushButton;

/**
 * @class LogDisplay
 * @brief 嵌入主窗口右侧的日志显示组件
 *
 * 内部维护一个 QTextEdit 作为只读日志区，支持：
 * - 三种内容追加入口：系统（灰）/ 接收（绿）/ 发送（蓝）
 * - 自动滚屏 / 自动换行
 * - 顶部"清除"、"保存"、自动滚屏/换行复选框
 * - 主题切换时通过 ThemeManager::SigThemeChanged 重新应用日志区 QSS
 */
class LogDisplay : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 构造日志显示控件
     * @param parent 父对象
     */
    explicit LogDisplay(QWidget* parent = nullptr);
    ~LogDisplay() override = default;

    /**
     * @brief 以指定颜色追加一段文本
     */
    void AppendText(const QString& text, const QColor& color);

    /**
     * @brief 以接收色（绿）追加一段已格式化日志
     */
    void AppendRecv(const QString& formatted);

    /**
     * @brief 以发送色（蓝）追加一段已格式化日志
     */
    void AppendSend(const QString& formatted);

    /**
     * @brief 以系统色（灰）追加一段文本
     */
    void AppendSystem(const QString& text);

    /** @brief 清空日志区 */
    void ClearAll();

    /**
     * @brief 取得日志区当前全部文本（纯文本，不含颜色等富文本格式）
     *
     * 给"保存到文件"使用，调用方应自行处理文件对话框、编码和错误提示。
     */
    QString GetLogText() const;

    /**
     * @brief 设置自动滚屏开关
     */
    void SetAutoScroll(bool enabled);

    /**
     * @brief 设置自动换行开关
     */
    void SetAutoWrap(bool enabled);

    /**
     * @brief 重新应用当前主题（响应 ThemeManager::SigThemeChanged）
     */
    void ApplyTheme();

signals:
    /** @brief 用户点击了"清除"按钮 */
    void SigClearClicked();
    /** @brief 用户点击了"保存"按钮 */
    void SigSaveClicked();
    /** @brief 自动滚屏复选框状态变化 */
    void SigAutoScrollToggled(bool checked);
    /** @brief 自动换行复选框状态变化 */
    void SigAutoWrapToggled(bool checked);

private:
    /** @brief 日志显示主体（只读 QTextEdit） */
    QTextEdit* m_textEdit = nullptr;
    /** @brief 是否启用自动滚屏（默认 true） */
    bool m_autoScroll = true;
    /** @brief 是否启用自动换行（默认 false） */
    bool m_autoWrap = false;
};
