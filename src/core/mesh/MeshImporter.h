#pragma once

#include "MeshData.h"
#include "common/Result.h"
#include <string>
#include <memory>

namespace m2c {

class MeshImporter {
public:
    Result<std::shared_ptr<MeshData>> import(const std::string& filePath);

    // Supported format check
    static bool isSupported(const std::string& extension);
    static std::vector<std::string> supportedExtensions();
};

} // namespace m2c
