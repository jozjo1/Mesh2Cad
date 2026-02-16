#include "core/pipeline/Pipeline.h"
#include "core/common/Logger.h"

#include <iostream>
#include <string>
#include <cstring>

void printUsage() {
    std::cout << "Mesh2Cad CLI - Mesh to CAD STEP Converter\n"
              << "Usage: mesh2cad_cli [options] <input_mesh> <output_step>\n\n"
              << "Options:\n"
              << "  -h, --help            Show this help message\n"
              << "  --version             AP version: 203 or 214 (default: 214)\n"
              << "  --units               Units: MM, IN, M (default: MM)\n"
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
    if (argc < 3) {
        printUsage();
        return 1;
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
            config.exportCfg.stepVersion = (ver == "203") ?
                m2c::ExportConfig::AP203 : m2c::ExportConfig::AP214;
        } else if (arg == "--units" && i + 1 < argc) {
            config.exportCfg.units = argv[++i];
        } else if (arg == "--sewing-tolerance" && i + 1 < argc) {
            config.brep.sewingTolerance = std::stof(argv[++i]);
        } else if (arg == "--ransac-threshold" && i + 1 < argc) {
            config.detection.ransacDistanceThreshold = std::stof(argv[++i]);
        } else if (arg == "--ransac-iterations" && i + 1 < argc) {
            config.detection.ransacMaxIterations = std::stoi(argv[++i]);
        } else if (arg == "--min-inlier-ratio" && i + 1 < argc) {
            config.detection.minInlierRatio = std::stof(argv[++i]);
        } else if (arg == "--smooth") {
            config.preprocess.smooth = true;
        } else if (arg == "--decimate" && i + 1 < argc) {
            config.preprocess.decimate = true;
            config.preprocess.targetFaceRatio = std::stof(argv[++i]);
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
        } else if (inputPath.empty()) {
            inputPath = arg;
        } else if (outputPath.empty()) {
            outputPath = arg;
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
