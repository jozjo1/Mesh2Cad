#pragma once

#include <QWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>

namespace m2c::gui {

class ExportPanel : public QWidget {
    Q_OBJECT
public:
    explicit ExportPanel(QWidget* parent = nullptr);

    QString outputPath() const;
    int stepVersion() const;  // 0 = AP203, 1 = AP214
    QString units() const;

signals:
    void exportRequested(const QString& outputPath);

private slots:
    void onBrowse();
    void onExport();

private:
    QLineEdit* m_pathEdit;
    QPushButton* m_browseBtn;
    QPushButton* m_exportBtn;
    QComboBox* m_versionCombo;
    QComboBox* m_unitsCombo;
};

} // namespace m2c::gui
