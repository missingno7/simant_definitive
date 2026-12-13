#pragma once

#include "simant/num.hpp"

namespace simant {

// Stable effect and song IDs from export/audio.json. Equal ticks retain
// insertion order.
struct AudioRequest {
    enum class Kind { effect, music, stop_music };
    Kind kind;
    i16 id;
    u32 tick;

    friend bool operator==(const AudioRequest&, const AudioRequest&) = default;
};

}  // namespace simant
