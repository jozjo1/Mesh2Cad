#pragma once

#include <QObject>
#include <QString>
#include "core/mesh/MeshData.h"
#include <memory>

namespace m2c::gui {

class ImportWorker : public QObject {
    Q_OBJECT
public:
    explicit ImportWorker(QObject* parent = nullptr);

public slots:
    void importFile(const QString& filePath);

signals:
    void importFinished(std::shared_ptr<m2c::MeshData> mesh);
    void importFailed(QString errorMessage);
};

} // namespace m2c::gui
