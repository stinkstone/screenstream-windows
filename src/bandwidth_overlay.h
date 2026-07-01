#pragma once

#ifdef _WIN32
#include <atomic>
#include <string>
#include <cstdint>

// Forward declarations
struct ID2D1Factory;
struct ID2D1RenderTarget;
struct ID2D1SolidColorBrush;
struct IDWriteFactory;
struct IDWriteTextFormat;

/**
 * @brief Real-time bandwidth overlay rendered at the bottom-right corner.
 *
 * Tracks TX/RX bytes, computes bitrate every second,
 * and renders text overlay via Direct2D.
 */
class BandwidthOverlay {
public:
    BandwidthOverlay();
    ~BandwidthOverlay();

    /** Call whenever a packet is sent from the transport layer. */
    void on_packet_sent(int bytes);

    /** Call whenever a packet is received at the transport layer. */
    void on_packet_recv(int bytes);

    /** Call every ~1 second to recalculate bitrate display. */
    void tick();

    /** Render the overlay onto a Direct2D render target. */
    void render(ID2D1RenderTarget *target);

    /** Enable/disable the overlay. */
    void set_enabled(bool enabled) { enabled_ = enabled; }
    bool enabled() const { return enabled_; }

private:
    void init_d2d();
    void init_dwrite();
    std::string format_bits_per_second(uint64_t bps) const;

    bool enabled_{true};
    bool initialized_{false};

    // Byte counters (raw)
    std::atomic<uint64_t> tx_bytes_{0};
    std::atomic<uint64_t> rx_bytes_{0};

    // Previous snapshot for bitrate calculation
    uint64_t last_tx_bytes_{0};
    uint64_t last_rx_bytes_{0};
    uint64_t last_tick_ms_{0};

    // Computed bitrate (bps)
    uint64_t tx_bps_{0};
    uint64_t rx_bps_{0};

    // Cached display text
    char display_text_[128]{};

    // Direct2D resources
    ID2D1Factory *d2d_factory_{nullptr};
    IDWriteFactory *dwrite_factory_{nullptr};
    ID2D1SolidColorBrush *text_brush_{nullptr};
    ID2D1SolidColorBrush *bg_brush_{nullptr};
    IDWriteTextFormat *text_format_{nullptr};
};

#endif  // _WIN32
