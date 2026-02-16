#include "LogPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QDateTime>

namespace m2c::gui {

LogPanel::LogPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* header = new QHBoxLayout();
    header->addWidget(new QLabel("Log Output"));
    header->addStretch();
    m_clearBtn = new QPushButton("Clear");
    m_clearBtn->setFixedWidth(60);
    header->addWidget(m_clearBtn);
    layout->addLayout(header);

    m_logView = new QTextEdit();
    m_logView->setReadOnly(true);
    m_logView->setFont(QFont("Consolas", 9));
    m_logView->setStyleSheet(
        "QTextEdit { background: #1e1e1e; color: #ccc; border: 1px solid #333; }");
    layout->addWidget(m_logView);

    connect(m_clearBtn, &QPushButton::clicked, this, &LogPanel::clear);
}

void LogPanel::appendLog(const QString& message, const QString& level) {
    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    QString color;

    if (level == "ERROR") color = "#f44";
    else if (level == "WARN") color = "#fa0";
    else if (level == "INFO") color = "#0af";
    else if (level == "DEBUG") color = "#888";
    else color = "#ccc";

    QString html = QString("<span style='color:#666'>%1</span> "
                          "<span style='color:%2'>[%3]</span> %4")
        .arg(timestamp, color, level, message.toHtmlEscaped());

    m_logView->append(html);
}

void LogPanel::clear() {
    m_logView->clear();
}

} // namespace m2c::gui
