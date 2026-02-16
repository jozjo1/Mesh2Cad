#include "ImportWorker.h"
#include "core/mesh/MeshImporter.h"

namespace m2c::gui {

ImportWorker::ImportWorker(QObject* parent)
    : QObject(parent)
{}

void ImportWorker::importFile(const QString& filePath) {
    m2c::MeshImporter importer;
    auto result = importer.import(filePath.toStdString());

    if (result.isOk()) {
        emit importFinished(result.value());
    } else {
        emit importFailed(QString::fromStdString(result.error().message));
    }
}

} // namespace m2c::gui
