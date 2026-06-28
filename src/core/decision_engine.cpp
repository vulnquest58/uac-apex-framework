#include "../../include/core/decision_engine.h"
#include <algorithm>

namespace UACApex {

std::vector<IElevationTechnique*> AdaptiveDecisionEngine::select_techniques(
    const ExecutionContext& ctx,
    const EnvironmentContext& env)
{
    auto all = TechniqueRegistry::instance().get_all();

    // Filter: blocked + unavailable
    std::vector<ScoredTechnique> scored;
    for (auto* t : all) {
        if (is_blocked(t->name(), ctx))    continue;
        if (!t->can_execute(ctx))          continue;

        scored.push_back({ t, score_technique(t, ctx, env) });
    }

    // Sort descending by score
    std::sort(scored.begin(), scored.end(),
        [](const ScoredTechnique& a, const ScoredTechnique& b){
            return a.score > b.score;
        });

    std::vector<IElevationTechnique*> out;
    for (auto& s : scored) out.push_back(s.technique);
    return out;
}

int AdaptiveDecisionEngine::score_technique(
    IElevationTechnique* t,
    const ExecutionContext& ctx,
    const EnvironmentContext& env) const
{
    int score = t->reliability_score() * 40 +
                t->stealth_score()     * 35;

    // Bonus for preferred techniques
    if (is_preferred(t->name(), ctx)) score += 2000;

    // Penalties for hostile environment
    if (env.has_edr)             score -= 1500;
    if (env.is_highly_monitored) score -= 1000;
    if (env.is_debugging)        score -= 800;

    return score;
}

bool AdaptiveDecisionEngine::is_blocked(const std::string& name, const ExecutionContext& ctx) const {
    for (auto& b : ctx.blocked_techniques)
        if (b == name) return true;
    return false;
}

bool AdaptiveDecisionEngine::is_preferred(const std::string& name, const ExecutionContext& ctx) const {
    for (auto& p : ctx.preferred_techniques)
        if (p == name) return true;
    return false;
}

} // namespace UACApex
