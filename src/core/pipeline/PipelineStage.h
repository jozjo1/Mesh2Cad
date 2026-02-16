#pragma once

#include "common/Types.h"
#include "common/Result.h"
#include "common/ProgressReporter.h"
#include <string>
#include <atomic>

namespace m2c {

struct PipelineContext;  // forward declaration

class PipelineStage {
public:
    virtual ~PipelineStage() = default;

    virtual PipelineStageId id() const = 0;
    virtual std::string name() const = 0;
    virtual Result<void> execute(PipelineContext& ctx) = 0;
    virtual bool canExecute(const PipelineContext& ctx) const = 0;

    void requestCancel() { m_cancelRequested.store(true); }
    bool isCancelled() const { return m_cancelRequested.load(); }
    void resetCancel() { m_cancelRequested.store(false); }

    void setProgressReporter(ProgressReporter* reporter) { m_progress = reporter; }

protected:
    void reportProgress(float fraction, const std::string& message = "") {
        if (m_progress) m_progress->report(fraction, message);
    }

    ProgressReporter* m_progress = nullptr;
    std::atomic<bool> m_cancelRequested{false};
};

} // namespace m2c
