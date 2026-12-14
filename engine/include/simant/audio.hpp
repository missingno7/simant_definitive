#pragma once

#include <cstddef>
#include <cstdint>

namespace simant {

// Stable effect and song IDs from export/audio.json. Equal ticks retain
// insertion order.
struct AudioRequest {
    enum class Kind { effect, music, stop_music };
    Kind kind;
    std::int16_t id;
    std::uint32_t tick;
    // Lengths of the pending output queues at emission. Clients draining all
    // three together can interleave requests with events and activity changes.
    std::size_t events_before{}, transitions_before{};

    friend bool operator==(const AudioRequest&, const AudioRequest&) = default;
};

}  // namespace simant
