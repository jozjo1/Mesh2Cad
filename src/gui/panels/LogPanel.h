#pragma once

#include <QWidget>
#include <QTextEdit>
#include <QPushButton>

namespace m2c::gui {

class LogPanel : public QWidget {
    Q_OBJECT
public:
    explicit LogPanel(QWidget* parent = nullptr);

    void appendLog(const QString& message, const QString& level = "INFO");
    void clear();

private:
    QTextEdit* m_logView;
    QPushButton* m_clearBtn;
};

} // namespace m2c::gui
