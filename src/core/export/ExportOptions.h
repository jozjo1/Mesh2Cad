#pragma once

#include <string>

namespace m2c {

struct ExportConfig {
    enum StepVersion { AP203, AP214 };
    StepVersion stepVersion = AP214;
    std::string units = "MM";
    std::string author;
    bool includeColors = true;
    bool includeNames = true;
    std::string outputPath;
};

} // namespace m2c
