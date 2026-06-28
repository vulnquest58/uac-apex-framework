#pragma once
#ifndef ENVIRONMENT_MODULE_H
#define ENVIRONMENT_MODULE_H

#include <windows.h>
#include <string>
#include <vector>

namespace UACApex {

struct EnvironmentContext {
    // OS
    std::string os_version;
    std::string os_build;
    int major_version   = 0;
    int minor_version   = 0;
    int build_number    = 0;

    // Security posture
    bool is_uac_enabled         = true;
    int  uac_level              = 5;     // 0-5
    bool is_admin               = false;
    bool is_system              = false;
    int  integrity_level        = 0;

    // Detection landscape
    std::vector<std::string> security_products;
    bool has_edr                = false;
    bool has_av                 = false;
    bool has_amsi               = true;
    bool has_etw                = true;
    bool is_vm                  = false;
    bool is_sandbox             = false;
    bool is_debugging           = false;
    bool is_highly_monitored    = false;
    int  etw_providers_count    = 0;
    int  active_processes_count = 0;

    // Identity
    std::string username;
    std::string domain;
    std::string current_directory;
};

// ==========================================================================
// ENVIRONMENT AWARENESS MODULE
// ==========================================================================

class EnvironmentAwarenessModule {
public:
    virtual ~EnvironmentAwarenessModule() = default;
    virtual EnvironmentContext gather_context() = 0;
};

class WindowsEnvironmentModule : public EnvironmentAwarenessModule {
public:
    EnvironmentContext gather_context() override;

private:
    void gather_os_info(EnvironmentContext& ctx);
    void gather_security_info(EnvironmentContext& ctx);
    void gather_detection_info(EnvironmentContext& ctx);
    void gather_identity_info(EnvironmentContext& ctx);

    bool is_process_running(const std::wstring& name) const;
    bool detect_vm() const;
    bool detect_sandbox() const;
    bool detect_debugger() const;
    bool check_amsi() const;

    // Cache
    EnvironmentContext cached_ctx_;
    DWORD cache_tick_ = 0;
    static constexpr DWORD CACHE_TTL_MS = 60000;
};

} // namespace UACApex

#endif // ENVIRONMENT_MODULE_H
