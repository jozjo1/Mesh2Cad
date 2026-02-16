#include "ImportWorker.h"
#include "core/mesh/MeshImporter.h"

namespace m2c::gui {

ImportWorker::ImportWorker(QObject* parent)
    : QObject(parent)
{}

void ImportWorker::importFile(const QString& filePath) {
    try {
        m2c::MeshImporter importer;
        auto result = importer.import(filePath.toStdString());

        if (result.isOk()) {
            emit importFinished(result.value());
        } else {
            emit importFailed(QString::fromStdString(result.error().message));
        }
    } catch (const std::exception& e) {
        emit importFailed(QString("Import exception: %1").arg(e.what()));
    } catch (...) {
        emit importFailed("Import failed with unknown exception");
    }
}

} // namespace m2c::gui
