#pragma once

#ifdef _WIN32
#include <string>
#include <functional>

namespace native_ui {

/**
 * @brief Configuration callbacks for the native UI.
 */
struct UICallbacks {
    std::function<void(const std::string &ip, int port)> on_start_stream;
    std::function<void()> on_stop_stream;
    std::function<void(int width, int height, int fps)> on_resolution_selected;
};

/**
 * @brief Launch the native configuration window (blocking).
 *
 * Creates a simple Win32 window with:
 *   - IP address input
 *   - Connect / Disconnect button
 *   - Resolution suggestions list
 *   - HDMI status indicator
 *   - Bandwidth monitor display
 *
 * @param callbacks User actions
 * @return Exit code.
 */
int run_window(const UICallbacks &callbacks);

/**
 * @brief Post a status update to the window (thread-safe).
 */
void update_status(const std::string &status);
void update_resolution_suggestions(const std::string &json_list);
void update_bandwidth(const std::string &tx, const std::string &rx);
void update_hdmi_status(bool detected);

}  // namespace native_ui

#endif  // _WIN32
