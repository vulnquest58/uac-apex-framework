# UAC Apex Framework (AEF) v4.0

> **Enterprise-Grade Adaptive UAC Elevation Framework for Windows Red Team Operations**

```
╔═══════════════════════════════════════════════════════════════╗
║  UAC APEX FRAMEWORK  v4.0                                    ║
║  Adaptive Elevation Framework (AEF)                         ║
║  Context-Aware · Resilient · Professional Red Team Grade    ║
╚═══════════════════════════════════════════════════════════════╝
```

[![Language](https://img.shields.io/badge/Language-C%2B%2B17-blue.svg)]()
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11-lightgrey.svg)]()
[![Build](https://img.shields.io/badge/Build-CMake%203.20%2B-green.svg)]()
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Version](https://img.shields.io/badge/version-4.0.0-brightgreen.svg)]()

> ⚠️ **For authorized penetration testing, red team operations, and security research only.**

---

## Architecture

```
main()
  └── ExecutionOrchestrator
        ├── PreFlightAnalysis     (risk scoring, env snapshot)
        ├── DecisionEngine        (technique selection & scoring)
        │     └── TechniqueRegistry → IElevationTechnique[]
        ├── ExecutionPhase        (retry + fallback logic)
        ├── ObservationPhase      (telemetry anomaly detection)
        └── CleanupPhase          (artifact removal)
```

### Core Components

| Component | Responsibility |
|-----------|---------------|
| `ExecutionOrchestrator` | Lifecycle manager, retry/fallback, emergency controls |
| `DecisionEngine` | Context-aware technique scoring and selection |
| `EnvironmentAwarenessModule` | OS, UAC, EDR, sandbox, debugger detection |
| `RiskAssessmentFramework` | Weighted risk scoring (detection + execution + evasion) |
| `IElevationTechnique` | Abstract interface for all bypass techniques |

### Implemented Techniques

| Technique | Method | Stealth | Reliability |
|-----------|--------|---------|-------------|
| `fodhelper` | ms-settings registry hijack | 65/100 | 75/100 |

---

## Project Structure

```
uac-apex-framework/
├── CMakeLists.txt
├── include/
│   ├── core/
│   │   ├── execution_orchestrator.h   Core lifecycle + exceptions
│   │   ├── decision_engine.h          Adaptive technique selector
│   │   ├── environment_module.h       OS/security environment snapshot
│   │   └── risk_assessment.h         Weighted risk scorer
│   └── techniques/
│       ├── technique_interface.h      IElevationTechnique + Registry
│       └── fodhelper.h                fodhelper bypass
├── src/
│   ├── main.cpp                       CLI entry point
│   ├── core/
│   │   ├── execution_orchestrator.cpp
│   │   ├── decision_engine.cpp
│   │   ├── environment_module.cpp
│   │   └── risk_assessment.cpp
│   └── techniques/
│       └── fodhelper.cpp
└── tests/
    └── test_orchestrator.cpp          GoogleTest/GoogleMock unit tests
```

---

## Build

### Requirements

- Windows 10/11 (64-bit)
- Visual Studio 2022 with C++ workload
- CMake ≥ 3.20

```powershell
# Clone
git clone https://github.com/vulnquest58/uac-apex-framework.git
cd uac-apex-framework

# Configure
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build --config Release

# Output: build/Release/aef.exe
```

### With Tests (requires GoogleTest)

```powershell
cmake -B build -DBUILD_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug -V
```

---

## Usage

```powershell
# Basic: elevate cmd.exe
.\aef.exe cmd.exe

# Dry-run (analysis only, no execution)
.\aef.exe --dry-run powershell.exe

# Stealth + cleanup + specific technique
.\aef.exe -t fodhelper -s -c cmd.exe /k whoami

# Block a technique
.\aef.exe -x fodhelper powershell.exe

# Custom timeout and retries
.\aef.exe -T 15000 -r 5 cmd.exe
```

### CLI Reference

| Flag | Description |
|------|-------------|
| `-t <name>` | Preferred technique |
| `-x <name>` | Block technique |
| `-s` | Stealth mode |
| `-c` | Cleanup artifacts after execution |
| `-r <n>` | Max retries (default: 3) |
| `-T <ms>` | Timeout in ms (default: 30000) |
| `--dry-run` | Pre-flight analysis only |

---

## Extending with New Techniques

```cpp
// 1. Create header in include/techniques/
class MyTechnique : public IElevationTechnique {
public:
    bool can_execute(const ExecutionContext& ctx) const override;
    ExecutionResult execute(const ExecutionContext& ctx) override;
    void cleanup() override;
    std::string name()              const override { return "my_technique"; }
    std::string version()           const override { return "1.0.0"; }
    std::string description()       const override { return "..."; }
    int stealth_score()             const override { return 80; }
    int reliability_score()         const override { return 70; }
    std::vector<std::string> requirements() const override { return {"Windows 10+"}; }
};

// 2. Register in main.cpp
TechniqueRegistry::instance().register_technique(std::make_unique<MyTechnique>());
```

---

## Mitigation

| Control | Defense |
|---------|---------|
| UAC set to "Always notify" | Eliminates auto-elevating COM tricks |
| Block `ms-settings` COM extension | Prevents fodhelper hijack |
| Application allowlisting (WDAC) | Blocks unauthorized binaries |
| EDR monitoring registry writes | Detects HKCU class hijacks |
| Process lineage monitoring | Detects unexpected parent/child chains |

---

## References

- [UACME](https://github.com/hfiref0x/UACME) — UAC bypass research reference
- [Windows Internals, Part 1 & 2](https://docs.microsoft.com/en-us/sysinternals/)
- [lolbas-project](https://lolbas-project.github.io/)

---

## Author

**VulnQuest** · [vulnquest58.github.io](https://vulnquest58.github.io)
