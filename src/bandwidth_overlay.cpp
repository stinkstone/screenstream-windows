#ifdef _WIN32
#include "bandwidth_overlay.h"

#include <d2d1.h>
#include <dwrite.h>
#include <chrono>
#include <cstdio>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

// Timer helpers
static uint64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

BandwidthOverlay::BandwidthOverlay() {
    last_tick_ms_ = now_ms();
}

BandwidthOverlay::~BandwidthOverlay() {
    if (text_format_) text_format_->Release();
    if (text_brush_) text_brush_->Release();
    if (bg_brush_) bg_brush_->Release();
    if (dwrite_factory_) dwrite_factory_->Release();
    if (d2d_factory_) d2d_factory_->Release();
}

void BandwidthOverlay::on_packet_sent(int bytes) {
    tx_bytes_ += bytes;
}

void BandwidthOverlay::on_packet_recv(int bytes) {
    rx_bytes_ += bytes;
}

void BandwidthOverlay::tick() {
    auto now = now_ms();
    auto elapsed = now - last_tick_ms_;
    if (elapsed < 900) return;  // Don't update too frequently

    uint64_t delta_tx = tx_bytes_ - last_tx_bytes_;
    uint64_t delta_rx = rx_bytes_ - last_rx_bytes_;

    // Bits per second
    tx_bps_ = static_cast<uint64_t>(delta_tx * 8.0 / (elapsed / 1000.0));
    rx_bps_ = static_cast<uint64_t>(delta_rx * 8.0 / (elapsed / 1000.0));

    last_tx_bytes_ = tx_bytes_;
    last_rx_bytes_ = rx_bytes_;
    last_tick_ms_ = now;

    // Build display string
    std::snprintf(display_text_, sizeof(display_text_),
                  "\xe2\x86\x91 %s  \xe2\x86\x93 %s",  // ↑ ↓ arrows
                  format_bits_per_second(tx_bps_).c_str(),
                  format_bits_per_second(rx_bps_).c_str());
}

void BandwidthOverlay::init_d2d() {
    if (initialized_) return;

    HRESULT hr;
    hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2d_factory_);
    if (FAILED(hr)) return;

    // Brushes are created per-render-target since they are device-dependent
    initialized_ = true;
}

void BandwidthOverlay::render(ID2D1RenderTarget *target) {
    if (!enabled_ || !target) return;

    if (!d2d_factory_) init_d2d();

    // Create brushes (device-dependent, need per render target)
    ID2D1SolidColorBrush *text_brush = nullptr;
    ID2D1SolidColorBrush *bg_brush = nullptr;

    D2D1_COLOR_F text_color = {1.0f, 1.0f, 1.0f, 1.0f};   // White
    D2D1_COLOR_F bg_color = {0.0f, 0.0f, 0.0f, 0.5f};     // Semi-black

    target->CreateSolidColorBrush(text_color, &text_brush);
    target->CreateSolidColorBrush(bg_color, &bg_brush);

    if (!text_brush || !bg_brush) {
        if (text_brush) text_brush->Release();
        if (bg_brush) bg_brush->Release();
        return;
    }

    // Create IDWriteTextFormat if not cached (per-target safe)
    IDWriteTextFormat *format = nullptr;
    if (!dwrite_factory_) {
        DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                            __uuidof(dwrite_factory_),
                            reinterpret_cast<IUnknown **>(&dwrite_factory_));
    }
    if (dwrite_factory_) {
        dwrite_factory_->CreateTextFormat(
            L"Arial", nullptr,
            DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            18.0f,  // font size
            L"en-us", &format);
    }

    if (format) {
        // Measure text
        std::wstring wtext(display_text_, display_text_ + strlen(display_text_));
        float text_width = 0, text_height = 0;

        // Simple fallback measure
        text_width = static_cast<float>(strlen(display_text_)) * 10.0f;
        text_height = 24.0f;

        D2D1_SIZE_F size = target->GetSize();
        float x = size.width - text_width - 30.0f;
        float y = size.height - 30.0f;

        // Background rectangle
        D2D1_RECT_F bg_rect = {
            x - 10.0f, y - text_height - 5.0f,
            x + text_width + 10.0f, y + 5.0f};
        target->FillRectangle(&bg_rect, bg_brush);

        // Text
        target->DrawTextW(wtext.c_str(), (UINT32)wtext.length(),
                          format,
                          D2D1::RectF(x, y - text_height, x + text_width, y),
                          text_brush);

        format->Release();
    }

    text_brush->Release();
    bg_brush->Release();
}

std::string BandwidthOverlay::format_bits_per_second(uint64_t bps) const {
    if (bps >= 1'000'000'000) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f Gbps", bps / 1'000'000'000.0);
        return buf;
    } else if (bps >= 1'000'000) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f Mbps", bps / 1'000'000.0);
        return buf;
    } else if (bps >= 1'000) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f Kbps", bps / 1'000.0);
        return buf;
    }
    return "0 bps";
}

#endif  // _WIN32
