#include "core/pipeline/Pipeline.h"
#include "core/common/Logger.h"
#include "ParseHelpers.h"

#include <iostream>
#include <string>

void printUsage() {
    std::cout << "Mesh2Cad CLI - Mesh to CAD STEP Converter\n"
              << "Usage: mesh2cad_cli [options] <input_mesh> <output_step>\n\n"
              << "Options:\n"
              << "  -h, --help            Show this help message\n"
              << "  --version <203|214>   STEP AP version (default: 214)\n"
              << "  --units <MM|IN|M>     Units (default: MM)\n"
              << "  --sewing-tolerance    Sewing tolerance in model units (default: 0.01)\n"
              << "  --ransac-threshold    RANSAC distance threshold (default: 0.5)\n"
              << "  --ransac-iterations   RANSAC max iterations (default: 10000)\n"
              << "  --min-inlier-ratio    Minimum inlier ratio for primitives (default: 0.85)\n"
              << "  --smooth              Enable mesh smoothing\n"
              << "  --decimate <ratio>    Decimate mesh to ratio (0.0-1.0)\n"
              << "  --no-detect-planes    Disable plane detection\n"
              << "  --no-detect-cylinders Disable cylinder detection\n"
              << "  --no-detect-spheres   Disable sphere detection\n"
              << "  --no-detect-cones     Disable cone detection\n"
              << "  --no-detect-tori      Disable torus detection\n"
              << "  --verbose             Enable verbose logging\n"
              << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    // Check for --help before full parsing (allows "mesh2cad_cli --help")
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            printUsage();
            return 0;
        }
    }

    m2c::Logger::init();

    m2c::PipelineConfig config;
    std::string inputPath;
    std::string outputPath;
    bool verbose = false;

    // Parse arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            printUsage();
            return 0;
        } else if (arg == "--version" && i + 1 < argc) {
            std::string ver = argv[++i];
            if (ver == "203") {
                config.exportCfg.stepVersion = m2c::ExportConfig::AP203;
            } else if (ver == "214") {
                config.exportCfg.stepVersion = m2c::ExportConfig::AP214;
            } else {
                std::cerr << "Error: --version must be 203 or 214, got '" << ver << "'\n";
                return 1;
            }
        } else if (arg == "--units" && i + 1 < argc) {
            std::string u = argv[++i];
            if (u == "MM" || u == "mm" || u == "IN" || u == "in" ||
                u == "INCH" || u == "inch" || u == "M" || u == "m") {
                config.exportCfg.units = u;
            } else {
                std::cerr << "Error: --units must be MM, IN, or M, got '" << u << "'\n";
                return 1;
            }
        } else if (arg == "--sewing-tolerance" && i + 1 < argc) {
            auto val = m2c::safeParseFloat(argv[++i], "--sewing-tolerance");
            if (!val) return 1;
            config.brep.sewingTolerance = *val;
        } else if (arg == "--ransac-threshold" && i + 1 < argc) {
            auto val = m2c::safeParseFloat(argv[++i], "--ransac-threshold");
            if (!val) return 1;
            config.detection.ransacDistanceThreshold = *val;
        } else if (arg == "--ransac-iterations" && i + 1 < argc) {
            auto val = m2c::safeParseInt(argv[++i], "--ransac-iterations");
            if (!val) return 1;
            config.detection.ransacMaxIterations = *val;
        } else if (arg == "--min-inlier-ratio" && i + 1 < argc) {
            auto val = m2c::safeParseFloat(argv[++i], "--min-inlier-ratio");
            if (!val) return 1;
            config.detection.minInlierRatio = *val;
        } else if (arg == "--smooth") {
            config.preprocess.smooth = true;
        } else if (arg == "--decimate" && i + 1 < argc) {
            config.preprocess.decimate = true;
            auto val = m2c::safeParseFloat(argv[++i], "--decimate");
            if (!val) return 1;
            config.preprocess.targetFaceRatio = *val;
        } else if (arg == "--no-detect-planes") {
            config.detection.detectPlanes = false;
        } else if (arg == "--no-detect-cylinders") {
            config.detection.detectCylinders = false;
        } else if (arg == "--no-detect-spheres") {
            config.detection.detectSpheres = false;
        } else if (arg == "--no-detect-cones") {
            config.detection.detectCones = false;
        } else if (arg == "--no-detect-tori") {
            config.detection.detectTori = false;
        } else if (arg == "--verbose") {
            verbose = true;
        } else if (arg[0] == '-') {
            std::cerr << "Error: Unknown option '" << arg << "'\n";
            printUsage();
            return 1;
        } else if (inputPath.empty()) {
            inputPath = arg;
        } else if (outputPath.empty()) {
            outputPath = arg;
        } else {
            std::cerr << "Error: Unexpected argument '" << arg << "'\n";
            printUsage();
            return 1;
        }
    }

    if (inputPath.empty() || outputPath.empty()) {
        std::cerr << "Error: Input and output paths are required.\n";
        printUsage();
        return 1;
    }

    config.inputPath = inputPath;
    config.exportCfg.outputPath = outputPath;

    std::cout << "Input:  " << inputPath << "\n"
              << "Output: " << outputPath << "\n"
              << std::endl;

    // Run pipeline
    m2c::Pipeline pipeline;
    pipeline.setConfig(config);

    pipeline.onStageStart([](m2c::PipelineStageId stage) {
        std::cout << "[*] " << m2c::stageName(stage) << "..." << std::endl;
    });

    pipeline.onStageComplete([](m2c::PipelineStageId stage, bool success) {
        if (success) {
            std::cout << "[+] " << m2c::stageName(stage) << " - done" << std::endl;
        } else {
            std::cerr << "[-] " << m2c::stageName(stage) << " - FAILED" << std::endl;
        }
    });

    pipeline.onProgress([verbose](m2c::PipelineStageId, float frac, const std::string& msg) {
        if (verbose && !msg.empty()) {
            std::cout << "    " << static_cast<int>(frac * 100) << "% " << msg << std::endl;
        }
    });

    auto result = pipeline.run(m2c::PipelineStageId::Import, m2c::PipelineStageId::Export);

    if (result.isOk()) {
        std::cout << "\nSuccess! STEP file written to: " << outputPath << std::endl;
        return 0;
    } else {
        std::cerr << "\nFailed: " << result.error().message << std::endl;
        return 1;
    }
}
