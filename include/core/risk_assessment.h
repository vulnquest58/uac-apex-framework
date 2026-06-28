#pragma once
#ifndef RISK_ASSESSMENT_H
#define RISK_ASSESSMENT_H

#include "environment_module.h"
#include "../techniques/technique_interface.h"

namespace UACApex {

struct RiskProfile {
    int overall_score       = 0;  // 0-100
    int detection_risk      = 0;
    int execution_risk      = 0;
    int evasion_risk        = 0;
    bool high_risk          = false;
    std::vector<std::string> risk_factors;
};

class RiskAssessmentFramework {
public:
    virtual ~RiskAssessmentFramework() = default;
    virtual int assess_risk(const EnvironmentContext& env, const ExecutionContext& ctx) = 0;
};

class DefaultRiskAssessor : public RiskAssessmentFramework {
public:
    int assess_risk(const EnvironmentContext& env, const ExecutionContext& ctx) override;
    RiskProfile full_profile(const EnvironmentContext& env, const ExecutionContext& ctx);

private:
    int detection_risk(const EnvironmentContext& env) const;
    int execution_risk(const EnvironmentContext& env, const ExecutionContext& ctx) const;
    int evasion_risk(const EnvironmentContext& env) const;
};

} // namespace UACApex

#endif // RISK_ASSESSMENT_H
