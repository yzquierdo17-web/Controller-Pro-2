#pragma once
#include "core/Config.hpp"
#include "core/RingBuffer.hpp"
#include <atomic>
#include <mutex>
#include <string>
namespace cp {
// Shared between the input loop (main thread) and the overlay thread.
struct TuningState {
    // Guarded by mu
    mutable std::mutex mu;
    Config cfg;                 // what the sliders show
    std::string input_name="(no controller)";
    std::string active_profile="default";

    // Requests from the overlay to the main loop
    std::atomic<bool> changes_pending{false};
    std::atomic<bool> save_requested{false};
    std::atomic<bool> revert_requested{false};
    std::atomic<bool> calibrate_requested{false};

    // Status
    std::atomic<bool> engine_enabled{true};
    std::atomic<bool> overlay_visible{true};
    std::atomic<bool> click_through{false};
    std::atomic<bool> calibrating{false};
    std::atomic<bool> connected{false};
    std::atomic<float> loop_hz{0.f};

    // Telemetry
    std::atomic<float> in_rx{0},in_ry{0},out_rx{0},out_ry{0};
    RingBuffer<float,480> trace_in_x,trace_in_y,trace_out_x,trace_out_y;
};
}
