#include "screen.hpp"
#include <iostream>

int main() try {
    using namespace ui;
    Measurements results;
    for (size_t n=0;n<std::size(cases);++n) {
        auto [d,advancing]=cases[n];
        Screen screen(script(Moment::pinned,d));
        results[n].reserve(frame_count);
        for (int i=0;i<frame_count;++i) {
            if (advancing && i%frames_per_step==0) screen.advance();
            double f=advancing ? (i%frames_per_step+1.)/frames_per_step : shot_fraction;
            results[n].push_back(screen.frame(f,1+i/60.));
        }
    }
    write_bench(SHOT_DIR,results);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
