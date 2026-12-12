#pragma once

#include "simant/num.hpp"

namespace simant {

// Stable effect and song IDs from export/audio.json. Equal ticks retain
// insertion order. A dialog can offer follow-up music until it closes.
// Ending that sequence withdraws only the unstarted cues.
struct AudioRequest {
    enum class Kind { effect, music, stop_music, queue_music, end_sequence };
    Kind kind;
    i16 id;
    u32 tick;

    friend bool operator==(const AudioRequest&, const AudioRequest&) = default;
};

}  // namespace simant
