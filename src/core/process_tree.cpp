#include "core/process_tree.hpp"

#include <algorithm>
#include <queue>
#include <string>

#include "core/protected_processes.hpp"

namespace core {

namespace {

constexpr uint32_t kIdleProcessId = 0;
constexpr uint32_t kSystemProcessId = 4;
constexpr uint32_t kServicesSessionId = 0;

uint32_t climbSameImageRoot(
    const ProcessIndex& index,
    uint32_t seedPid,
    const ProcessEligibilityContext& context) {
    const auto seedIt = index.byPid.find(seedPid);
    if (seedIt == index.byPid.end()) {
        return seedPid;
    }

    const std::wstring seedImage = toLowerAscii(seedIt->second->imageName);
    if (isGenericHostProcess(seedImage)) {
        return seedPid;
    }

    uint32_t rootPid = seedPid;
    std::unordered_set<uint32_t> visitedAncestors;
    visitedAncestors.insert(rootPid);

    while (true) {
        const ProcessDescriptor* currentProcess = index.byPid.at(rootPid);
        const uint32_t parentPid = currentProcess->parentPid;
        if (!isEligibleUserProcess(index, parentPid, context)) {
            break;
        }

        if (!visitedAncestors.insert(parentPid).second) {
            break;
        }

        const ProcessDescriptor* parentProcess = index.byPid.at(parentPid);
        const std::wstring parentImage = toLowerAscii(parentProcess->imageName);
        if (parentImage != seedImage) {
            break;
        }

        rootPid = parentPid;
    }

    return rootPid;
}

}  // namespace

ProcessIndex buildProcessIndex(const std::vector<ProcessDescriptor>& processes) {
    ProcessIndex index;
    index.byPid.reserve(processes.size());
    index.childrenByParent.reserve(processes.size());

    for (const auto& process : processes) {
        index.byPid[process.pid] = &process;
        if (process.parentPid != kIdleProcessId && process.parentPid != process.pid) {
            index.childrenByParent[process.parentPid].push_back(process.pid);
        }
    }

    return index;
}

bool hasProtectedDiskFreezeAncestor(const ProcessIndex& index, uint32_t startPid) {
    std::unordered_set<uint32_t> visited;
    uint32_t cursor = startPid;

    while (visited.insert(cursor).second) {
        const auto currentIt = index.byPid.find(cursor);
        if (currentIt == index.byPid.end()) {
            return false;
        }

        const uint32_t parentPid = currentIt->second->parentPid;
        if (parentPid == kIdleProcessId || parentPid == cursor) {
            return false;
        }

        const auto parentIt = index.byPid.find(parentPid);
        if (parentIt == index.byPid.end()) {
            return false;
        }

        const ProcessDescriptor& parent = *parentIt->second;
        if (isProtectedDiskFreezeProcess(parent.imageName, parent.executablePath)) {
            return true;
        }

        cursor = parentPid;
    }

    return false;
}

bool isEligibleUserProcess(
    const ProcessIndex& index,
    uint32_t pid,
    const ProcessEligibilityContext& context) {
    if (pid == kIdleProcessId || pid == kSystemProcessId || pid == context.currentPid) {
        return false;
    }

    const auto iterator = index.byPid.find(pid);
    if (iterator == index.byPid.end()) {
        return false;
    }

    const ProcessDescriptor& process = *iterator->second;
    if (process.sessionId == kServicesSessionId || process.sessionId != context.currentSessionId) {
        return false;
    }

    if (isProtectedSystemProcess(process.imageName)) {
        return false;
    }

    if (isProtectedDiskFreezeProcess(process.imageName, process.executablePath)) {
        return false;
    }

    return !hasProtectedDiskFreezeAncestor(index, pid);
}

bool isEligibleHiddenOrTrayProcess(
    const ProcessIndex& index,
    uint32_t pid,
    const ProcessEligibilityContext& context) {
    if (!isEligibleUserProcess(index, pid, context)) {
        return false;
    }

    const ProcessDescriptor& process = *index.byPid.at(pid);
    if (isProtectedWindowsSystemPath(process.executablePath)) {
        return false;
    }

    return !isConsoleHostProcess(process.imageName);
}

std::unordered_set<uint32_t> resolveMultiProcessRoots(
    const ProcessIndex& index,
    const std::unordered_set<uint32_t>& seedPids,
    const ProcessEligibilityContext& context) {
    std::unordered_set<uint32_t> rootPids;
    rootPids.reserve(seedPids.size());

    for (uint32_t seedPid : seedPids) {
        rootPids.insert(climbSameImageRoot(index, seedPid, context));
    }

    return rootPids;
}

std::vector<uint32_t> expandDescendantTrees(
    const ProcessIndex& index,
    const std::unordered_set<uint32_t>& rootPids,
    const ProcessEligibilityContext& context) {
    std::unordered_set<uint32_t> killSet;
    std::queue<uint32_t> frontier;

    for (uint32_t rootPid : rootPids) {
        if (killSet.insert(rootPid).second) {
            frontier.push(rootPid);
        }
    }

    while (!frontier.empty()) {
        const uint32_t currentPid = frontier.front();
        frontier.pop();

        const auto childIt = index.childrenByParent.find(currentPid);
        if (childIt == index.childrenByParent.end()) {
            continue;
        }

        for (uint32_t childPid : childIt->second) {
            if (isEligibleUserProcess(index, childPid, context) && killSet.insert(childPid).second) {
                frontier.push(childPid);
            }
        }
    }

    std::vector<uint32_t> sortedPids(killSet.begin(), killSet.end());
    std::sort(sortedPids.begin(), sortedPids.end());
    return sortedPids;
}

}  // namespace core
