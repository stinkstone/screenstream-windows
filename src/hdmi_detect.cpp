#ifdef _WIN32
#include "hdmi_detect.h"

#include <Windows.h>
#include <winuser.h>
#include <vector>

// For DisplayConfig API
#include <winternl.h>
#pragma comment(lib, "user32.lib")

namespace hdmi {

bool has_hdmi_connected() {
    LONG result;
    UINT32 path_count = 0;
    UINT32 mode_count = 0;

    // First call to get counts
    result = GetDisplayConfigBufferSizes(
        QDC_ONLY_ACTIVE_PATHS, &path_count, &mode_count);
    if (result != ERROR_SUCCESS) {
        return false;  // Fall back: assume no HDMI
    }

    std::vector<DISPLAYCONFIG_PATH_INFO> paths(path_count);
    std::vector<DISPLAYCONFIG_MODE_INFO> modes(mode_count);

    result = QueryDisplayConfig(
        QDC_ONLY_ACTIVE_PATHS,
        &path_count, paths.data(),
        &mode_count, modes.data(),
        nullptr);
    if (result != ERROR_SUCCESS) {
        return false;
    }

    for (auto &path : paths) {
        DISPLAYCONFIG_TARGET_DEVICE_NAME target = {};
        target.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME;
        target.header.size = sizeof(target);
        target.header.adapterId = path.targetInfo.adapterId;
        target.header.id = path.targetInfo.id;

        result = DisplayConfigGetDeviceInfo(&target.header);
        if (result != ERROR_SUCCESS) {
            continue;
        }

        // Check if connected via HDMI
        if (target.outputTechnology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_HDMI ||
            target.outputTechnology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DVI_HDMI) {
            return true;
        }
    }

    return false;
}

}  // namespace hdmi

#endif  // _WIN32
