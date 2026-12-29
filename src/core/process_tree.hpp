#pragma once

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "core/process_selector.hpp"

namespace core {

struct ProcessIndex {
    std::unordered_map<uint32_t, const ProcessDescriptor*> byPid;
    std::unordered_map<uint32_t, std::vector<uint32_t>> childrenByParent;
};

struct ProcessEligibilityContext {
    uint32_t currentPid = 0;
    uint32_t currentSessionId = 0;
};

ProcessIndex buildProcessIndex(const std::vector<ProcessDescriptor>& processes);

bool hasProtectedDiskFreezeAncestor(const ProcessIndex& index, uint32_t startPid);

bool isEligibleUserProcess(
    const ProcessIndex& index,
    uint32_t pid,
    const ProcessEligibilityContext& context);

bool isEligibleHiddenOrTrayProcess(
    const ProcessIndex& index,
    uint32_t pid,
    const ProcessEligibilityContext& context);

std::unordered_set<uint32_t> resolveMultiProcessRoots(
    const ProcessIndex& index,
    const std::unordered_set<uint32_t>& seedPids,
    const ProcessEligibilityContext& context);

std::vector<uint32_t> expandDescendantTrees(
    const ProcessIndex& index,
    const std::unordered_set<uint32_t>& rootPids,
    const ProcessEligibilityContext& context);

}  // namespace core
