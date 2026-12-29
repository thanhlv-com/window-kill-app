#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace core {

enum class TerminationScope {
    OpenWindowsOnly,
    OpenAndSystemTray
};

struct WindowDescriptor {
    uint64_t handleId = 0;
    uint32_t ownerPid = 0;
    std::vector<uint32_t> hostedChildPids;
    std::wstring className;
    bool isVisible = false;
    bool isCloaked = false;
    bool isToolWindow = false;
    bool isAppWindow = false;
    bool hasOwnerWindow = false;
    bool isOnOtherVirtualDesktop = false;
    bool isMessageOnly = false;
};

struct ProcessDescriptor {
    uint32_t pid = 0;
    uint32_t parentPid = 0;
    uint32_t sessionId = 0;
    std::wstring imageName;
    std::wstring executablePath;
};

struct KillPlan {
    std::vector<uint32_t> pidsToTerminate;
    std::vector<uint64_t> explorerWindowsToClose;
};

struct KillPlanRequest {
    const std::vector<WindowDescriptor>* windows = nullptr;
    const std::vector<ProcessDescriptor>* processes = nullptr;
    uint32_t currentPid = 0;
    uint32_t currentSessionId = 0;
    TerminationScope scope = TerminationScope::OpenWindowsOnly;
};

KillPlan buildKillPlan(const KillPlanRequest& request);

}  // namespace core
