#pragma once
#ifndef EXECUTION_ORCHESTRATOR_H
#define EXECUTION_ORCHESTRATOR_H

#include <windows.h>
#include <vector>
#include <memory>
#include <chrono>
#include <stdexcept>
#include "decision_engine.h"
#include "environment_module.h"
#include "risk_assessment.h"
#include "../techniques/technique_interface.h"

namespace UACApex {

// ==========================================================================
// EXCEPTIONS
// ==========================================================================

class ElevationException : public std::runtime_error {
public:
    explicit ElevationException(const std::string& msg) : std::runtime_error(msg) {}
    virtual int code() const = 0;
};

class PreconditionFailedException : public ElevationException {
public:
    explicit PreconditionFailedException(const std::string& msg) : ElevationException(msg) {}
    int code() const override { return 1001; }
};

class TechniqueFailedException : public ElevationException {
public:
    explicit TechniqueFailedException(const std::string& msg) : ElevationException(msg) {}
    int code() const override { return 2001; }
};

class CriticalSecurityException : public ElevationException {
public:
    explicit CriticalSecurityException(const std::string& msg) : ElevationException(msg) {}
    int code() const override { return 3001; }
};

// ==========================================================================
// PRE-FLIGHT REPORT
// ==========================================================================

struct PreExecutionReport {
    bool is_safe_to_proceed                 = false;
    int risk_score                          = 100;
    std::string selected_technique;
    std::vector<std::string> alternatives;
    std::string warning_message;
    std::chrono::milliseconds analysis_time{0};
};

// ==========================================================================
// EXECUTION ORCHESTRATOR
// ==========================================================================

class ExecutionOrchestrator {
public:
    ExecutionOrchestrator(
        std::unique_ptr<DecisionEngine>             decision_engine,
        std::unique_ptr<EnvironmentAwarenessModule> env_module,
        std::unique_ptr<RiskAssessmentFramework>    risk_assessor
    );
    ~ExecutionOrchestrator();

    // Main API
    ExecutionResult     execute(const ExecutionContext& ctx);
    PreExecutionReport  pre_flight_analysis(const ExecutionContext& ctx);

    // Emergency controls
    void emergency_shutdown();
    void emergency_cleanup();

    // Configuration
    void set_max_retries(int n)       { max_retries_    = n;       }
    void set_timeout_ms(DWORD ms)     { timeout_ms_     = ms;      }
    void set_verbose_logging(bool v)  { verbose_logging_ = v;     }

private:
    std::unique_ptr<DecisionEngine>             decision_engine_;
    std::unique_ptr<EnvironmentAwarenessModule> env_module_;
    std::unique_ptr<RiskAssessmentFramework>    risk_assessor_;

    int   max_retries_     = 3;
    DWORD timeout_ms_      = 30000;
    bool  verbose_logging_ = false;
    bool  is_executing_    = false;

    std::chrono::steady_clock::time_point start_time_;
    ExecutionResult current_result_;

    ExecutionResult execute_with_resilience(const ExecutionContext& ctx);
    ExecutionResult execute_technique_safely(
        IElevationTechnique* technique,
        const ExecutionContext& ctx,
        int attempt);
    ExecutionResult fallback_to_safe_mode(const ExecutionContext& ctx);
    bool            attempt_recovery(const ExecutionContext& ctx, const std::exception& e);
    void            observe_execution(const ExecutionResult& result);
    void            detect_telemetry_anomalies();
    bool            perform_cleanup(const ExecutionContext& ctx, const ExecutionResult& result);
    void            emergency_wipe();
};

} // namespace UACApex

#endif // EXECUTION_ORCHESTRATOR_H
