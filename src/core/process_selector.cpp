#include "core/process_selector.hpp"

#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>

#include "core/protected_processes.hpp"

namespace core {

namespace {

bool isOpenAppWindow(const WindowDescriptor& win) noexcept {
    if (win.isMessageOnly || !win.isVisible) {
        return false;
    }

    if (win.isCloaked && !win.isOnOtherVirtualDesktop) {
        return false;
    }

    if (isShellDesktopWindowClass(win.className)) {
        return false;
    }

    if (win.isAppWindow) {
        return true;
    }

    return !win.hasOwnerWindow && !win.isToolWindow;
}

}  // namespace

KillPlan buildKillPlan(
    const std::vector<WindowDescriptor>& windows,
    const std::vector<ProcessDescriptor>& processes,
    uint32_t currentPid,
    uint32_t currentSessionId,
    TerminationScope scope) {
    KillPlan plan;

    std::unordered_map<uint32_t, const ProcessDescriptor*> byPid;
    byPid.reserve(processes.size());

    std::unordered_map<uint32_t, std::vector<uint32_t>> childrenByParent;
    childrenByParent.reserve(processes.size());

    for (const auto& proc : processes) {
        byPid[proc.pid] = &proc;
        if (proc.parentPid != 0 && proc.parentPid != proc.pid) {
            childrenByParent[proc.parentPid].push_back(proc.pid);
        }
    }

    auto hasProtectedDiskFreezeAncestor = [&](uint32_t startPid) -> bool {
        std::unordered_set<uint32_t> visited;
        uint32_t cursor = startPid;
        while (visited.insert(cursor).second) {
            const auto it = byPid.find(cursor);
            if (it == byPid.end()) {
                return false;
            }
            const uint32_t parentPid = it->second->parentPid;
            if (parentPid == 0 || parentPid == cursor) {
                return false;
            }
            const auto parentIt = byPid.find(parentPid);
            if (parentIt == byPid.end()) {
                return false;
            }
            if (isProtectedDiskFreezeProcess(
                    parentIt->second->imageName,
                    parentIt->second->executablePath)) {
                return true;
            }
            cursor = parentPid;
        }
        return false;
    };

    auto isEligible = [&](uint32_t pid) -> bool {
        if (pid == 0 || pid == 4 || pid == currentPid) {
            return false;
        }
        const auto it = byPid.find(pid);
        if (it == byPid.end()) {
            return false;
        }
        const ProcessDescriptor* proc = it->second;
        if (proc->sessionId == 0 || proc->sessionId != currentSessionId) {
            return false;
        }
        if (isProtectedSystemProcess(proc->imageName)) {
            return false;
        }
        if (isProtectedDiskFreezeProcess(proc->imageName, proc->executablePath)) {
            return false;
        }
        if (hasProtectedDiskFreezeAncestor(pid)) {
            return false;
        }
        return true;
    };

    auto isEligibleForHiddenOrTray = [&](uint32_t pid) -> bool {
        if (!isEligible(pid)) {
            return false;
        }
        const ProcessDescriptor* proc = byPid[pid];
        if (isProtectedWindowsSystemPath(proc->executablePath)) {
            return false;
        }
        if (toLowerAscii(proc->imageName) == L"conhost.exe") {
            return false;
        }
        return true;
    };

    std::unordered_set<uint32_t> seedPids;
    std::unordered_set<uint64_t> explorerHandles;

    for (const auto& win : windows) {
        if (isOpenAppWindow(win)) {
            if (isFileExplorerFolderClass(win.className)) {
                if (win.handleId != 0 && explorerHandles.insert(win.handleId).second) {
                    plan.explorerWindowsToClose.push_back(win.handleId);
                }
                continue;
            }

            const auto ownerIt = byPid.find(win.ownerPid);
            if (ownerIt != byPid.end() && isUwpFrameHostProcess(ownerIt->second->imageName)) {
                for (uint32_t childPid : win.hostedChildPids) {
                    if (childPid != win.ownerPid && isEligible(childPid)) {
                        seedPids.insert(childPid);
                    }
                }
                continue;
            }

            if (isEligible(win.ownerPid)) {
                seedPids.insert(win.ownerPid);
            }
            continue;
        }

        if (scope != TerminationScope::OpenAndSystemTray) {
            continue;
        }

        if (isShellDesktopWindowClass(win.className) || isFileExplorerFolderClass(win.className)) {
            continue;
        }

        // Preserve suspended/cloaked UWP hosts (ApplicationFrameHost.exe).
        const auto ownerIt = byPid.find(win.ownerPid);
        if (ownerIt != byPid.end() && isUwpFrameHostProcess(ownerIt->second->imageName)) {
            continue;
        }

        if (isEligibleForHiddenOrTray(win.ownerPid)) {
            seedPids.insert(win.ownerPid);
        }
    }

    // Resolve multi-process application roots (same executable ancestor) and all descendants
    std::unordered_set<uint32_t> rootPids;
    for (uint32_t seedPid : seedPids) {
        uint32_t rootPid = seedPid;
        const ProcessDescriptor* seedProc = byPid[seedPid];
        const std::wstring seedImage = toLowerAscii(seedProc->imageName);

        if (!isGenericHostProcess(seedImage)) {
            std::unordered_set<uint32_t> visitedAncestors;
            visitedAncestors.insert(rootPid);

            while (true) {
                const uint32_t parentPid = byPid[rootPid]->parentPid;
                if (!isEligible(parentPid) || !visitedAncestors.insert(parentPid).second) {
                    break;
                }
                const std::wstring parentImage = toLowerAscii(byPid[parentPid]->imageName);
                if (parentImage != seedImage) {
                    break;
                }
                rootPid = parentPid;
            }
        }

        rootPids.insert(rootPid);
    }

    std::unordered_set<uint32_t> killSet;
    std::queue<uint32_t> frontier;

    for (uint32_t rootPid : rootPids) {
        if (killSet.insert(rootPid).second) {
            frontier.push(rootPid);
        }
    }

    while (!frontier.empty()) {
        const uint32_t current = frontier.front();
        frontier.pop();

        const auto childIt = childrenByParent.find(current);
        if (childIt == childrenByParent.end()) {
            continue;
        }

        for (uint32_t childPid : childIt->second) {
            if (isEligible(childPid) && killSet.insert(childPid).second) {
                frontier.push(childPid);
            }
        }
    }

    plan.pidsToTerminate.assign(killSet.begin(), killSet.end());
    std::sort(plan.pidsToTerminate.begin(), plan.pidsToTerminate.end());
    return plan;
}

}  // namespace core
