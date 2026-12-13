#pragma once

#include <cstdint>

namespace simant {

// Stable effect and song IDs from export/audio.json. Equal ticks retain
// insertion order.
struct AudioRequest {
    enum class Kind { effect, music, stop_music };
    Kind kind;
    std::int16_t id;
    std::uint32_t tick;

    friend bool operator==(const AudioRequest&, const AudioRequest&) = default;
};

}  // namespace simant
