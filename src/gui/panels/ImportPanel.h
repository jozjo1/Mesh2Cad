#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>

namespace m2c::gui {

class ImportPanel : public QWidget {
    Q_OBJECT
public:
    explicit ImportPanel(QWidget* parent = nullptr);

    QString filePath() const;
    void setMeshInfo(int vertices, int faces, const QString& format);

signals:
    void importRequested(const QString& filePath);

private slots:
    void onBrowse();
    void onImport();

private:
    QLineEdit* m_pathEdit;
    QPushButton* m_browseBtn;
    QPushButton* m_importBtn;
    QLabel* m_infoLabel;
};

} // namespace m2c::gui
