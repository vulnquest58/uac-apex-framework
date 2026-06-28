#include "../../include/core/risk_assessment.h"
#include <algorithm>

namespace UACApex {

int DefaultRiskAssessor::assess_risk(const EnvironmentContext& env, const ExecutionContext& ctx) {
    auto profile = full_profile(env, ctx);
    return profile.overall_score;
}

RiskProfile DefaultRiskAssessor::full_profile(const EnvironmentContext& env, const ExecutionContext& ctx) {
    RiskProfile p;
    p.detection_risk  = detection_risk(env);
    p.execution_risk  = execution_risk(env, ctx);
    p.evasion_risk    = evasion_risk(env);
    p.overall_score   = (p.detection_risk * 40 + p.execution_risk * 35 + p.evasion_risk * 25) / 100;
    p.overall_score   = std::clamp(p.overall_score, 0, 100);
    p.high_risk       = (p.overall_score > 70);

    if (env.has_edr)           p.risk_factors.push_back("EDR detected");
    if (env.is_debugging)      p.risk_factors.push_back("Debugger detected");
    if (env.is_sandbox)        p.risk_factors.push_back("Sandbox environment");
    if (env.is_highly_monitored) p.risk_factors.push_back("Highly monitored system");
    return p;
}

int DefaultRiskAssessor::detection_risk(const EnvironmentContext& env) const {
    int risk = 10;
    if (env.has_edr)               risk += 40;
    if (env.has_av)                risk += 20;
    if (env.has_amsi)              risk += 15;
    if (env.is_highly_monitored)   risk += 20;
    return std::clamp(risk, 0, 100);
}

int DefaultRiskAssessor::execution_risk(const EnvironmentContext& env, const ExecutionContext& ctx) const {
    int risk = 20;
    if (!env.is_uac_enabled)       risk -= 10;  // No UAC = easier
    if (env.is_admin)              risk -= 15;
    if (env.is_system)             risk -= 20;
    if (ctx.stealth_mode)          risk -= 10;
    return std::clamp(risk, 0, 100);
}

int DefaultRiskAssessor::evasion_risk(const EnvironmentContext& env) const {
    int risk = 30;
    if (env.is_debugging)          risk += 30;
    if (env.is_sandbox)            risk += 25;
    if (env.is_vm)                 risk += 10;
    return std::clamp(risk, 0, 100);
}

} // namespace UACApex
