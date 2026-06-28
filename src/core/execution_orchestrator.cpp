#include "../../include/core/execution_orchestrator.h"
#include <thread>
#include <chrono>
#include <algorithm>
#include <stdexcept>

namespace UACApex {

ExecutionOrchestrator::ExecutionOrchestrator(
    std::unique_ptr<DecisionEngine>             de,
    std::unique_ptr<EnvironmentAwarenessModule> em,
    std::unique_ptr<RiskAssessmentFramework>    ra
) : decision_engine_(std::move(de)),
    env_module_(std::move(em)),
    risk_assessor_(std::move(ra)) {}

ExecutionOrchestrator::~ExecutionOrchestrator() {
    if (is_executing_) emergency_shutdown();
}

PreExecutionReport ExecutionOrchestrator::pre_flight_analysis(const ExecutionContext& ctx) {
    auto start = std::chrono::steady_clock::now();
    PreExecutionReport report;

    try {
        auto env = env_module_->gather_context();
        report.risk_score = risk_assessor_->assess_risk(env, ctx);

        auto techniques = decision_engine_->select_techniques(ctx, env);
        if (!techniques.empty()) {
            report.selected_technique = techniques[0]->name();
            for (size_t i = 1; i < std::min((size_t)3, techniques.size()); ++i)
                report.alternatives.push_back(techniques[i]->name());
        }

        report.is_safe_to_proceed = (report.risk_score < 70) && !techniques.empty();
        if (!report.is_safe_to_proceed)
            report.warning_message = "Risk too high or no viable technique available";

    } catch (const std::exception& e) {
        report.warning_message = std::string("Analysis failed: ") + e.what();
    }

    report.analysis_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start);
    return report;
}

ExecutionResult ExecutionOrchestrator::execute(const ExecutionContext& ctx) {
    is_executing_ = true;
    start_time_   = std::chrono::steady_clock::now();
    current_result_ = {};

    try {
        auto report = pre_flight_analysis(ctx);
        if (!report.is_safe_to_proceed) {
            current_result_.error_message = report.warning_message;
            is_executing_ = false;
            return current_result_;
        }

        current_result_ = execute_with_resilience(ctx);
        observe_execution(current_result_);
        if (ctx.cleanup_after) perform_cleanup(ctx, current_result_);

    } catch (const CriticalSecurityException& e) {
        current_result_.error_message = e.what();
        current_result_.success = false;
        emergency_shutdown();
    } catch (const std::exception& e) {
        current_result_.error_message = e.what();
        current_result_.success = false;
    }

    is_executing_ = false;
    return current_result_;
}

ExecutionResult ExecutionOrchestrator::execute_with_resilience(const ExecutionContext& ctx) {
    ExecutionResult result;

    auto env        = env_module_->gather_context();
    auto techniques = decision_engine_->select_techniques(ctx, env);
    if (techniques.empty()) {
        result.error_message = "No suitable techniques available";
        return result;
    }

    for (auto* tech : techniques) {
        result.techniques_attempted.push_back(tech->name());

        for (int attempt = 0; attempt < max_retries_; ++attempt) {
            try {
                auto r = execute_technique_safely(tech, ctx, attempt);
                if (r.success) {
                    r.techniques_attempted = result.techniques_attempted;
                    r.retry_count = attempt;
                    return r;
                }
                if (r.partial_success) {
                    attempt_recovery(ctx, std::runtime_error("partial"));
                    continue;
                }
            } catch (const PreconditionFailedException&) {
                break; // no point retrying
            } catch (const TechniqueFailedException&) {
                if (attempt < max_retries_ - 1)
                    std::this_thread::sleep_for(std::chrono::milliseconds(500 * (attempt + 1)));
            } catch (const CriticalSecurityException&) {
                throw;
            }
        }
    }

    return fallback_to_safe_mode(ctx);
}

ExecutionResult ExecutionOrchestrator::execute_technique_safely(
    IElevationTechnique* technique,
    const ExecutionContext& ctx,
    int /*attempt*/)
{
    if (!technique->can_execute(ctx))
        throw PreconditionFailedException("Technique cannot execute in current context");

    ExecutionResult result;
    std::exception_ptr eptr;
    bool done = false;

    std::thread t([&]{
        try   { result = technique->execute(ctx); done = true; }
        catch (...) { eptr = std::current_exception(); }
    });

    DWORD tms = (ctx.timeout_ms > 0) ? ctx.timeout_ms : timeout_ms_;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(tms);
    t.join(); // simplified — real impl would use timed join

    if (eptr) std::rethrow_exception(eptr);
    return result;
}

ExecutionResult ExecutionOrchestrator::fallback_to_safe_mode(const ExecutionContext&) {
    ExecutionResult r;
    r.technique_used   = "SAFE_MODE";
    r.partial_success  = true;
    r.error_message    = "All techniques exhausted; entering safe mode";
    return r;
}

bool ExecutionOrchestrator::attempt_recovery(const ExecutionContext&, const std::exception&) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    return true;
}

void ExecutionOrchestrator::observe_execution(const ExecutionResult& result) {
    detect_telemetry_anomalies();
    (void)result;
}

void ExecutionOrchestrator::detect_telemetry_anomalies() {
    // Placeholder: lightweight check for unexpected child processes
}

bool ExecutionOrchestrator::perform_cleanup(const ExecutionContext&, const ExecutionResult& result) {
    for (auto& artifact : result.artifacts_created) {
        DeleteFileA(artifact.c_str());
    }
    return true;
}

void ExecutionOrchestrator::emergency_shutdown() {
    is_executing_ = false;
    emergency_cleanup();
}

void ExecutionOrchestrator::emergency_cleanup() {
    emergency_wipe();
}

void ExecutionOrchestrator::emergency_wipe() {
    // Nuclear cleanup: remove all known artifacts
    // Implementation depends on registered technique artifacts
}

} // namespace UACApex
