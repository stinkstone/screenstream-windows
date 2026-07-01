#ifdef _WIN32
#include "native_ui.h"

#include <Windows.h>
#include <CommCtrl.h>
#include <string>
#include <thread>
#include <mutex>

#pragma comment(lib, "comctl32.lib")

namespace native_ui {

// --- Forward declarations ---
static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// --- Global window state ---
static HWND g_hwnd = nullptr;
static HWND g_ip_edit = nullptr;
static HWND g_connect_btn = nullptr;
static HWND g_status_text = nullptr;
static HWND g_res_list = nullptr;
static HWND g_bandwidth_text = nullptr;
static HWND g_hdmi_text = nullptr;
static HWND g_res_combo = nullptr;
static UICallbacks g_callbacks;

static std::mutex g_status_mutex;
static std::string g_status;
static std::string g_bandwidth;
static std::string g_res_suggestions;
static bool g_hdmi_detected = false;

// --- Window dimensions ---
constexpr int WIDTH = 420;
constexpr int HEIGHT = 380;

int run_window(const UICallbacks &callbacks) {
    g_callbacks = callbacks;

    HINSTANCE hInst = GetModuleHandle(nullptr);

    // Register window class
    const wchar_t CLASS_NAME[] = L"ScreenStreamConfigWindow";

    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = CLASS_NAME;
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    // Create window
    RECT screen_rect;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &screen_rect, 0);
    int x = (screen_rect.right - WIDTH) / 2;
    int y = (screen_rect.bottom - HEIGHT) / 2;

    g_hwnd = CreateWindowEx(
        0, CLASS_NAME, L"ScreenStream - 投屏控制",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        x, y, WIDTH, HEIGHT,
        nullptr, nullptr, hInst, nullptr);

    if (!g_hwnd) return 1;

    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);

    // Message loop
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    g_hwnd = nullptr;
    return 0;
}

void update_status(const std::string &status) {
    std::lock_guard<std::mutex> lock(g_status_mutex);
    g_status = status;
    if (g_status_text) {
        PostMessage(g_hwnd, WM_USER + 1, 0, 0);
    }
}

void update_bandwidth(const std::string &tx, const std::string &rx) {
    std::lock_guard<std::mutex> lock(g_status_mutex);
    g_bandwidth = "\xe2\x86\x91 " + tx + "  \xe2\x86\x93 " + rx;
    if (g_bandwidth_text) {
        PostMessage(g_hwnd, WM_USER + 2, 0, 0);
    }
}

void update_resolution_suggestions(const std::string &json_list) {
    std::lock_guard<std::mutex> lock(g_status_mutex);
    g_res_suggestions = json_list;
    if (g_res_combo) {
        PostMessage(g_hwnd, WM_USER + 3, 0, 0);
    }
}

void update_hdmi_status(bool detected) {
    g_hdmi_detected = detected;
    if (g_hdmi_text) {
        PostMessage(g_hwnd, WM_USER + 4, 0, 0);
    }
}

// --- Window Procedure ---
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE);

        int y = 20;
        int label_w = 100;
        int edit_w = 200;
        int btn_w = 80;
        int margin = 20;

        // HDMI Status
        g_hdmi_text = CreateWindow(L"STATIC", L"HDMI: 检测中...",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            margin, y, WIDTH - 2 * margin, 20,
            hwnd, nullptr, hInst, nullptr);

        y += 30;

        // IP Address label + edit
        CreateWindow(L"STATIC", L"TV IP 地址:",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            margin, y, label_w, 24,
            hwnd, nullptr, hInst, nullptr);

        g_ip_edit = CreateWindow(L"EDIT", L"192.168.1.",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT,
            margin + label_w, y, edit_w, 24,
            hwnd, nullptr, hInst, nullptr);

        g_connect_btn = CreateWindow(L"BUTTON", L"连接",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            margin + label_w + edit_w + 10, y, btn_w, 24,
            hwnd, nullptr, hInst, nullptr);

        y += 40;

        // Resolution suggestion
        CreateWindow(L"STATIC", L"建议分辨率:",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            margin, y, label_w, 24,
            hwnd, nullptr, hInst, nullptr);

        g_res_combo = CreateWindow(L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | CBS_HASSTRINGS,
            margin + label_w, y, edit_w + btn_w, 200,
            hwnd, nullptr, hInst, nullptr);

        // Default items
        SendMessage(g_res_combo, CB_ADDSTRING, 0, (LPARAM)L"1920x1080 @ 60fps (默认)");
        SendMessage(g_res_combo, CB_ADDSTRING, 0, (LPARAM)L"1280x720 @ 60fps");
        SendMessage(g_res_combo, CB_ADDSTRING, 0, (LPARAM)L"1920x1080 @ 30fps");
        SendMessage(g_res_combo, CB_SETCURSEL, 0, 0);

        y += 35;

        // Status text
        g_status_text = CreateWindow(L"STATIC", L"就绪",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            margin, y, WIDTH - 2 * margin, 20,
            hwnd, nullptr, hInst, nullptr);

        y += 30;

        // Bandwidth display
        g_bandwidth_text = CreateWindow(L"STATIC", L"\xe2\x86\x91 0 Mbps  \xe2\x86\x93 0 Mbps",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            margin, y, WIDTH - 2 * margin, 20,
            hwnd, nullptr, hInst, nullptr);

        y += 30;

        // Search button
        CreateWindow(L"BUTTON", L"搜索局域网设备",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            margin, y, 150, 30,
            hwnd, nullptr, hInst, nullptr);

        break;
    }

    case WM_COMMAND: {
        if (LOWORD(wParam) == BN_CLICKED) {
            HWND btn = (HWND)lParam;

            if (btn == g_connect_btn) {
                // Read IP from edit box
                wchar_t ip_buf[64] = {};
                GetWindowText(g_ip_edit, ip_buf, 64);
                std::wstring ws(ip_buf);
                std::string ip(ws.begin(), ws.end());

                SetWindowText(g_connect_btn, L"连接中...");
                EnableWindow(g_connect_btn, FALSE);

                if (g_callbacks.on_start_stream) {
                    g_callbacks.on_start_stream(ip, 5000);
                }
            }
        }
        break;
    }

    case WM_USER + 1: {  // Status update
        std::lock_guard<std::mutex> lock(g_status_mutex);
        std::wstring ws(g_status.begin(), g_status.end());
        SetWindowText(g_status_text, ws.c_str());
        break;
    }

    case WM_USER + 2: {  // Bandwidth update
        std::lock_guard<std::mutex> lock(g_status_mutex);
        std::wstring ws(g_bandwidth.begin(), g_bandwidth.end());
        SetWindowText(g_bandwidth_text, ws.c_str());
        break;
    }

    case WM_USER + 3: {  // Resolution suggestions
        // Re-populate combo box from JSON (simplified)
        break;
    }

    case WM_USER + 4: {  // HDMI status
        SetWindowText(g_hdmi_text,
            g_hdmi_detected ? L"HDMI: \xe2\x9c\x93 已检测到直连" : L"HDMI: \xe2\x9c\x97 未检测到，使用网络投屏");
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

}  // namespace native_ui

#endif  // _WIN32
