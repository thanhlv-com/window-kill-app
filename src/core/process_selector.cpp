#include "core/process_selector.hpp"

#include <unordered_set>

#include "core/process_tree.hpp"
#include "core/protected_processes.hpp"

namespace core {

namespace {

struct SeedCollectionState {
    const ProcessIndex& index;
    ProcessEligibilityContext eligibility;
    std::unordered_set<uint32_t> seedPids;
    std::unordered_set<uint64_t> explorerHandles;
    std::vector<uint64_t> explorerWindowsToClose;
};

bool isOpenAppWindow(const WindowDescriptor& window) noexcept {
    if (window.isMessageOnly || !window.isVisible) {
        return false;
    }

    if (window.isCloaked && !window.isOnOtherVirtualDesktop) {
        return false;
    }

    if (isShellDesktopWindowClass(window.className)) {
        return false;
    }

    if (window.isAppWindow) {
        return true;
    }

    return !window.hasOwnerWindow && !window.isToolWindow;
}

bool isOwnedByUwpFrameHost(const ProcessIndex& index, uint32_t ownerPid) {
    const auto ownerIt = index.byPid.find(ownerPid);
    return ownerIt != index.byPid.end() && isUwpFrameHostProcess(ownerIt->second->imageName);
}

void collectOpenWindowTarget(const WindowDescriptor& window, SeedCollectionState& state) {
    if (isFileExplorerFolderClass(window.className)) {
        if (window.handleId == 0) {
            return;
        }

        const auto inserted = state.explorerHandles.insert(window.handleId);
        if (inserted.second) {
            state.explorerWindowsToClose.push_back(window.handleId);
        }

        return;
    }

    if (isOwnedByUwpFrameHost(state.index, window.ownerPid)) {
        for (uint32_t childPid : window.hostedChildPids) {
            if (childPid != window.ownerPid &&
                isEligibleUserProcess(state.index, childPid, state.eligibility)) {
                state.seedPids.insert(childPid);
            }
        }

        return;
    }

    if (isEligibleUserProcess(state.index, window.ownerPid, state.eligibility)) {
        state.seedPids.insert(window.ownerPid);
    }
}

void collectHiddenOrTrayTarget(const WindowDescriptor& window, SeedCollectionState& state) {
    if (isShellDesktopWindowClass(window.className) || isFileExplorerFolderClass(window.className)) {
        return;
    }

    // Preserve suspended/cloaked UWP hosts (ApplicationFrameHost.exe).
    if (isOwnedByUwpFrameHost(state.index, window.ownerPid)) {
        return;
    }

    if (isEligibleHiddenOrTrayProcess(state.index, window.ownerPid, state.eligibility)) {
        state.seedPids.insert(window.ownerPid);
    }
}

}  // namespace

KillPlan buildKillPlan(const KillPlanRequest& request) {
    KillPlan plan;
    if (request.windows == nullptr || request.processes == nullptr) {
        return plan;
    }

    const ProcessIndex index = buildProcessIndex(*request.processes);
    const ProcessEligibilityContext eligibility{request.currentPid, request.currentSessionId};
    SeedCollectionState state{index, eligibility, {}, {}, {}};

    for (const auto& window : *request.windows) {
        if (isOpenAppWindow(window)) {
            collectOpenWindowTarget(window, state);
            continue;
        }

        if (request.scope == TerminationScope::OpenAndSystemTray) {
            collectHiddenOrTrayTarget(window, state);
        }
    }

    const std::unordered_set<uint32_t> rootPids =
        resolveMultiProcessRoots(index, state.seedPids, eligibility);

    plan.pidsToTerminate = expandDescendantTrees(index, rootPids, eligibility);
    plan.explorerWindowsToClose = std::move(state.explorerWindowsToClose);
    return plan;
}

}  // namespace core
