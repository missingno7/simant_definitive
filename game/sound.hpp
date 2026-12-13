#pragma once

#include "play.hpp"
#include "simant/mixer.hpp"

namespace play {
// One output path for the SDL stream and headless captures. The host can
// discard a batch (no device), or render startup without queuing stale PCM.
class Sound {
    simant::u32 tick{};
    std::optional<simant::audio::Mixer> mixer;
public:
    explicit Sound(const simant::audio::Bank* bank) {
        if (bank) mixer.emplace(*bank);
    }
    using Write = std::function<void(std::span<const simant::resources::Byte>)>;
    void flush(Session& session,const Write& write={},bool startup=false) {
        const auto requests=session.audio();
        if (!mixer) return;
        if (startup && !requests.empty()) tick=requests.front().tick;
        auto advance=[&](simant::u32 now) {
            while (tick!=now) {
                const auto pcm=mixer->render_tick();
                ++tick;
                if (!startup && write) write(pcm);
            }
        };
        for (const auto& request:requests) {
            advance(request.tick);
            mixer->dispatch(request);
        }
        advance(simant::progress(session.game()).logical_ticks);
        mixer->finish_pass();
    }
};
} // namespace play
