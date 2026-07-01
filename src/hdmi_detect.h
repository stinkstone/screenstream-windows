#pragma once

#ifdef _WIN32

namespace hdmi {

/**
 * @brief Check if any active display is connected via HDMI.
 *
 * Uses QueryDisplayConfig to enumerate active display paths
 * and checks if the output technology is HDMI (or DVI_HDMI).
 *
 * @return true if at least one HDMI-connected display is found.
 */
bool has_hdmi_connected();

}  // namespace hdmi

#endif  // _WIN32
