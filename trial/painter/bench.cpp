#include "screen.hpp"
#include <iostream>

int main() try {
    using namespace trial;
    using namespace painter;
    offscreen();
    Measurements results;
    for (size_t i=0; i<std::size(cases); ++i) {
        const auto [display,advancing]=cases[i];
        auto plan=script(Moment::pinned,display);
        Screen ui(plan);
        replay(ui,plan);
        ui.verify(Moment::pinned);
        for (int j=0; j<frame_count; ++j) {
            if (advancing && j%frames_per_step==0) ui.advance();
            double fraction=advancing ? (j%frames_per_step+1.)/frames_per_step : shot_fraction;
            results[i].push_back(ui.frame(fraction,1000+16*j));
        }
    }
    write_bench(SHOT_DIR,results);
    SDL_Quit();
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
