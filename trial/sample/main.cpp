#include "output.hpp"
#include "world.hpp"
#include <iostream>

int main() try {
    using namespace trial;
    constexpr Display d = shots[0];
    std::vector<std::uint8_t> pixels(d.width*d.height*4);
    for (auto moment : moments) {
        const auto session = at(moment);
        render(session, camera(session, d.width, d.height, d.scale), shot_fraction, pixels);
        const auto path = shot_path(SAMPLE_DIR, moment, d);
        write_png(path, d.width, d.height, pixels);
        std::cout << path.filename().string() << " step " << session.step();
        if (const auto& pin = session.pinned()) {
            std::cout << " #" << std::uint64_t(pin->last.id);
            if (pin->gone) std::cout << " gone (" << Strings{}(pin->cause) << ")";
        }
        std::cout << '\n';
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
