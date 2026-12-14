#include "script.hpp"

namespace trial {

Script script(Moment m, Display display) {
    Script result{display, {m == Moment::long_text}, {}};
    auto& a = result.actions;
    auto click = [&](Region region) {
        for (auto event : {Pointer::move, Pointer::press, Pointer::release})
            a.emplace_back(Mouse{event, region});
    };
    if (m == Moment::start) return result;
    a.emplace_back(RunTo{selection_step});
    click(Region::worker);
    a.emplace_back(RunTo{step_of(m)});
    click(Region::statistics_toggle);
    click(Region::black_food);
    if (m == Moment::long_text) {
        a.emplace_back(Mouse{Pointer::move, Region::inspector_edge});
        a.emplace_back(Mouse{Pointer::press, Region::inspector_edge});
        a.emplace_back(Mouse{Pointer::move, Region::window, .99, .5});
        a.emplace_back(Mouse{Pointer::release, Region::window, .99, .5});
    }
    if (m == Moment::refused) {
        a.emplace_back(Mouse{Pointer::move, Region::attack});
    } else {
        a.emplace_back(Mouse{Pointer::move, Region::window, .02, .02});
    }
    // Focus starts on the clicked third series. Traverse the other seven and range.
    if (m == Moment::focus)
        for (int i = 0; i < 8; ++i) a.emplace_back(Key::tab);
    return result;
}

} // namespace trial
