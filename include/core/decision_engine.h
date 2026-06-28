#pragma once
#ifndef DECISION_ENGINE_H
#define DECISION_ENGINE_H

#include "environment_module.h"
#include "../techniques/technique_interface.h"
#include <vector>
#include <memory>

namespace UACApex {

class DecisionEngine {
public:
    virtual ~DecisionEngine() = default;
    virtual std::vector<IElevationTechnique*> select_techniques(
        const ExecutionContext& ctx,
        const EnvironmentContext& env) = 0;
};

class AdaptiveDecisionEngine : public DecisionEngine {
public:
    std::vector<IElevationTechnique*> select_techniques(
        const ExecutionContext& ctx,
        const EnvironmentContext& env) override;

private:
    // Score techniques for current environment
    struct ScoredTechnique {
        IElevationTechnique* technique;
        int score;
    };

    int score_technique(
        IElevationTechnique* t,
        const ExecutionContext& ctx,
        const EnvironmentContext& env) const;

    bool is_blocked(const std::string& name, const ExecutionContext& ctx) const;
    bool is_preferred(const std::string& name, const ExecutionContext& ctx) const;
};

} // namespace UACApex

#endif // DECISION_ENGINE_H
