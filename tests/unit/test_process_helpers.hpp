#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

#include "core/process_selector.hpp"

namespace test_helpers {

constexpr uint32_t kDefaultSelfPid = 900;
constexpr uint32_t kDefaultSessionId = 1;

inline bool containsPid(const std::vector<uint32_t>& pids, uint32_t targetPid) {
    return std::find(pids.begin(), pids.end(), targetPid) != pids.end();
}

inline bool containsHandle(const std::vector<uint64_t>& handles, uint64_t targetHandle) {
    return std::find(handles.begin(), handles.end(), targetHandle) != handles.end();
}

inline core::KillPlan runKillPlan(
    const std::vector<core::WindowDescriptor>& windows,
    const std::vector<core::ProcessDescriptor>& processes,
    core::TerminationScope scope = core::TerminationScope::OpenWindowsOnly) {
    const core::KillPlanRequest request{
        &windows,
        &processes,
        kDefaultSelfPid,
        kDefaultSessionId,
        scope
    };
    return core::buildKillPlan(request);
}

}  // namespace test_helpers
