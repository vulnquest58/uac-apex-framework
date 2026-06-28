#pragma once
#ifndef TECHNIQUE_INTERFACE_H
#define TECHNIQUE_INTERFACE_H

#include <windows.h>
#include <string>
#include <vector>

namespace UACApex {

struct ExecutionContext;
struct ExecutionResult;

// ==========================================================================
// EXECUTION RESULT
// ==========================================================================

struct ExecutionResult {
    bool success            = false;
    bool partial_success    = false;
    std::string technique_used;
    std::vector<std::string> techniques_attempted;
    int retry_count         = 0;
    DWORD exit_code         = 0;
    std::string error_message;
    std::vector<std::string> artifacts_created;
    std::vector<std::string> artifacts_cleaned;
};

// ==========================================================================
// EXECUTION CONTEXT
// ==========================================================================

struct ExecutionContext {
    std::wstring target_command;
    std::wstring working_directory;
    std::vector<std::wstring> arguments;
    std::vector<std::wstring> environment_variables;
    DWORD timeout_ms                        = 30000;
    bool stealth_mode                       = false;
    bool cleanup_after                      = true;
    int max_retries                         = 3;
    std::vector<std::string> preferred_techniques;
    std::vector<std::string> blocked_techniques;
};

// ==========================================================================
// ELEVATION TECHNIQUE INTERFACE
// ==========================================================================

class IElevationTechnique {
public:
    virtual ~IElevationTechnique() = default;

    // Core interface
    virtual bool          can_execute(const ExecutionContext& ctx) const  = 0;
    virtual ExecutionResult execute(const ExecutionContext& ctx)          = 0;
    virtual void          cleanup()                                       = 0;

    // Metadata
    virtual std::string   name()              const = 0;
    virtual std::string   version()           const = 0;
    virtual std::string   description()       const = 0;
    virtual int           stealth_score()     const = 0; // 0-100
    virtual int           reliability_score() const = 0; // 0-100
    virtual std::vector<std::string> requirements() const = 0;

protected:
    // Shared helpers
    bool is_auto_elevate_target(const std::wstring& path) const;
    bool write_registry_command(const std::wstring& key, const std::wstring& cmd) const;
    bool delete_registry_key(const std::wstring& key) const;
    bool launch_target(const std::wstring& target, const std::wstring& cmd) const;
};

// ==========================================================================
// TECHNIQUE REGISTRY (singleton)
// ==========================================================================

class TechniqueRegistry {
public:
    static TechniqueRegistry& instance() {
        static TechniqueRegistry inst;
        return inst;
    }

    void register_technique(std::unique_ptr<IElevationTechnique> t) {
        techniques_.push_back(std::move(t));
    }

    std::vector<IElevationTechnique*> get_all() const {
        std::vector<IElevationTechnique*> out;
        for (auto& t : techniques_) out.push_back(t.get());
        return out;
    }

    IElevationTechnique* get_by_name(const std::string& name) const {
        for (auto& t : techniques_)
            if (t->name() == name) return t.get();
        return nullptr;
    }

private:
    TechniqueRegistry() = default;
    std::vector<std::unique_ptr<IElevationTechnique>> techniques_;
};

} // namespace UACApex

#endif // TECHNIQUE_INTERFACE_H
