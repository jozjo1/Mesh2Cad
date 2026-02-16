#include "StepExporter.h"
#include "common/Logger.h"

#include <STEPControl_Writer.hxx>
#include <STEPControl_StepModelType.hxx>
#include <Interface_Static.hxx>
#include <IFSelect_ReturnStatus.hxx>

#include <XSControl_WorkSession.hxx>
#include <XSControl_TransferWriter.hxx>

namespace m2c {

Result<void> StepExporter::exportStep(const TopoDS_Shape& shape,
                                       const ExportConfig& config)
{
    if (shape.IsNull()) {
        return Result<void>::failure(
            {Error::Code::ExportFailed, "Cannot export null shape", ""});
    }

    if (config.outputPath.empty()) {
        return Result<void>::failure(
            {Error::Code::ExportFailed, "Output path not specified", ""});
    }

    M2C_LOG_INFO("Exporting STEP to: {}", config.outputPath);

    try {
        STEPControl_Writer writer;

        // Set STEP version
        if (config.stepVersion == ExportConfig::AP203) {
            Interface_Static::SetCVal("write.step.schema", "AP203");
        } else {
            Interface_Static::SetCVal("write.step.schema", "AP214IS");
        }

        // Set units
        if (config.units == "MM" || config.units == "mm") {
            Interface_Static::SetCVal("write.step.unit", "MM");
        } else if (config.units == "INCH" || config.units == "inch" || config.units == "IN") {
            Interface_Static::SetCVal("write.step.unit", "INCH");
        } else if (config.units == "M" || config.units == "m") {
            Interface_Static::SetCVal("write.step.unit", "M");
        }

        // Set author if provided
        if (!config.author.empty()) {
            Interface_Static::SetCVal("write.step.header.author", config.author.c_str());
        }

        // Product name
        Interface_Static::SetCVal("write.step.product.name", "Mesh2Cad Export");

        // Transfer shape
        IFSelect_ReturnStatus status = writer.Transfer(
            shape, STEPControl_AsIs);

        if (status != IFSelect_RetDone) {
            return Result<void>::failure(
                {Error::Code::ExportFailed,
                 "STEP transfer failed with status " + std::to_string(static_cast<int>(status)),
                 ""});
        }

        // Write file
        IFSelect_ReturnStatus writeStatus = writer.Write(config.outputPath.c_str());

        if (writeStatus != IFSelect_RetDone) {
            return Result<void>::failure(
                {Error::Code::ExportFailed,
                 "STEP file write failed with status " + std::to_string(static_cast<int>(writeStatus)),
                 ""});
        }

        M2C_LOG_INFO("STEP export successful: {}", config.outputPath);
        return Result<void>::success();

    } catch (const Standard_Failure& e) {
        return Result<void>::failure(
            {Error::Code::ExportFailed,
             std::string("OCCT exception: ") + e.GetMessageString(), ""});
    }
}

} // namespace m2c
