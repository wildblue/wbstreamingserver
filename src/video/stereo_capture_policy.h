#pragma once

namespace fpv_streamer {

// Timestamp pairing requires two successfully initialized, non-synthetic sources.
constexpr bool timestamp_pairing_sources_are_live(
    bool left_initialized, bool left_uses_samples,
    bool right_initialized, bool right_uses_samples) noexcept {
    return left_initialized && right_initialized &&
           !left_uses_samples && !right_uses_samples;
}

} // namespace fpv_streamer
