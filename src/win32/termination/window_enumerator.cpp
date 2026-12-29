#include "win32/termination/window_enumerator.hpp"

#include <dwmapi.h>

#include <array>
#include <cstddef>
#include <string_view>
#include <unordered_set>
#include <utility>

#include "core/protected_processes.hpp"

namespace win32 {

namespace {

constexpr size_t kMaxWindowClassNameLength = 256;
constexpr std::wstring_view kCoreWindowClassName = L"windows.ui.core.corewindow";

struct WindowCloakStatus {
    bool isCloaked = false;
    bool isOnOtherVirtualDesktop = false;
};

struct ChildPidCollector {
    uint32_t framePid = 0;
    std::unordered_set<uint32_t> uniquePids;
    std::vector<uint32_t> pids;
};

struct WindowEnumContext {
    const std::unordered_map<uint32_t, std::wstring>* imageByPid = nullptr;
    IVirtualDesktopManager* virtualDesktopManager = nullptr;
    bool includeHiddenWindows = false;
    std::vector<core::WindowDescriptor> windows;
};

WindowCloakStatus inspectWindowCloakStatus(
    HWND windowHandle,
    IVirtualDesktopManager* virtualDesktopManager,
    bool isUwpFrameOrCoreWindow) noexcept {
    DWORD cloakedFlags = 0;
    const HRESULT cloakResult = DwmGetWindowAttribute(
        windowHandle,
        DWMWA_CLOAKED,
        &cloakedFlags,
        sizeof(cloakedFlags));
    if (FAILED(cloakResult) || cloakedFlags == 0) {
        return {false, false};
    }

    if (cloakedFlags != DWM_CLOAKED_SHELL) {
        return {true, false};
    }

    if (virtualDesktopManager == nullptr) {
        return {true, !isUwpFrameOrCoreWindow};
    }

    BOOL onCurrentDesktop = TRUE;
    if (FAILED(virtualDesktopManager->IsWindowOnCurrentVirtualDesktop(
            windowHandle,
            &onCurrentDesktop))) {
        return {true, !isUwpFrameOrCoreWindow};
    }

    if (onCurrentDesktop != FALSE) {
        return {true, false};
    }

    GUID desktopId = GUID_NULL;
    const bool hasValidDesktop =
        SUCCEEDED(virtualDesktopManager->GetWindowDesktopId(windowHandle, &desktopId)) &&
        IsEqualGUID(desktopId, GUID_NULL) == FALSE;
    return {true, hasValidDesktop};
}

BOOL CALLBACK collectChildPidsProc(HWND childWindowHandle, LPARAM lParam) {
    auto* collector = reinterpret_cast<ChildPidCollector*>(lParam);
    DWORD childPid = 0;
    GetWindowThreadProcessId(childWindowHandle, &childPid);
    if (childPid == 0 || childPid == collector->framePid) {
        return TRUE;
    }

    auto& uniquePids = collector->uniquePids;
    if (uniquePids.insert(childPid).second) {
        collector->pids.push_back(childPid);
    }

    return TRUE;
}

bool isOwnedByUwpFrameHost(
    const std::unordered_map<uint32_t, std::wstring>* imageByPid,
    DWORD ownerPid) {
    if (imageByPid == nullptr) {
        return false;
    }

    const auto iterator = imageByPid->find(ownerPid);
    return iterator != imageByPid->end() && core::isUwpFrameHostProcess(iterator->second);
}

std::vector<uint32_t> collectHostedUwpChildPids(HWND windowHandle, DWORD ownerPid) {
    ChildPidCollector collector{};
    collector.framePid = ownerPid;
    EnumChildWindows(windowHandle, &collectChildPidsProc, reinterpret_cast<LPARAM>(&collector));
    return std::move(collector.pids);
}

BOOL CALLBACK enumTopLevelWindowsProc(HWND windowHandle, LPARAM lParam) {
    auto* context = reinterpret_cast<WindowEnumContext*>(lParam);
    const bool visible = IsWindowVisible(windowHandle) != FALSE;
    if (!visible && !context->includeHiddenWindows) {
        return TRUE;
    }

    DWORD ownerPid = 0;
    GetWindowThreadProcessId(windowHandle, &ownerPid);
    if (ownerPid == 0) {
        return TRUE;
    }

    const std::wstring className = queryWindowClassName(windowHandle);
    const bool isUwpHost = isOwnedByUwpFrameHost(context->imageByPid, ownerPid);

    WindowCloakStatus cloakStatus{};
    if (visible) {
        const bool isCoreWindow = core::toLowerAscii(className) == kCoreWindowClassName;
        cloakStatus = inspectWindowCloakStatus(
            windowHandle,
            context->virtualDesktopManager,
            isUwpHost || isCoreWindow);
    }

    const LONG_PTR extendedStyle = GetWindowLongPtrW(windowHandle, GWL_EXSTYLE);

    core::WindowDescriptor descriptor{};
    descriptor.handleId = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(windowHandle));
    descriptor.ownerPid = ownerPid;
    descriptor.className = className;
    descriptor.isVisible = visible;
    descriptor.isCloaked = cloakStatus.isCloaked;
    descriptor.isToolWindow = (extendedStyle & WS_EX_TOOLWINDOW) != 0;
    descriptor.isAppWindow = (extendedStyle & WS_EX_APPWINDOW) != 0;
    descriptor.hasOwnerWindow = GetWindow(windowHandle, GW_OWNER) != nullptr;
    descriptor.isOnOtherVirtualDesktop = cloakStatus.isOnOtherVirtualDesktop;

    if (visible && isUwpHost && (!descriptor.isCloaked || descriptor.isOnOtherVirtualDesktop)) {
        descriptor.hostedChildPids = collectHostedUwpChildPids(windowHandle, ownerPid);
    }

    context->windows.push_back(std::move(descriptor));
    return TRUE;
}

}  // namespace

std::wstring queryWindowClassName(HWND windowHandle) {
    std::array<wchar_t, kMaxWindowClassNameLength> classBuffer{};
    const int classLength = GetClassNameW(
        windowHandle,
        classBuffer.data(),
        static_cast<int>(classBuffer.size()));
    if (classLength <= 0) {
        return {};
    }

    return std::wstring(classBuffer.data(), static_cast<size_t>(classLength));
}

std::vector<core::WindowDescriptor> collectTopLevelWindows(
    const std::unordered_map<uint32_t, std::wstring>& imageByPid,
    IVirtualDesktopManager* virtualDesktopManager,
    bool includeHiddenWindows) {
    WindowEnumContext context{&imageByPid, virtualDesktopManager, includeHiddenWindows, {}};
    EnumWindows(&enumTopLevelWindowsProc, reinterpret_cast<LPARAM>(&context));
    return std::move(context.windows);
}

}  // namespace win32
