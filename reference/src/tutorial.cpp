#include "simant/tutorial.hpp"
#include "simant/game_commands.hpp"
#include "session_view.hpp"

namespace simant {

// recon: GiveLesson (src/simulation/tutorial.c)
void Game::on_lesson(StepInput a, i16 number) {
    auto& action = action_samples(a);
    if (action.edit.clock) {
        const auto [picture, text] = lesson_content(*this, number);
        run_picture_window(*this, 15 * 18, picture, text);
    } else modal_draws(*this, action);
}

// recon: LessonDone (src/simulation/tutorial.c)
i16 Game::lesson_navigation() const { return view.origin[1] + view.origin[0]; }

// recon: LessonDone (src/simulation/tutorial.c)
bool Game::lesson_action(LessonGoal goal, StepInput a) const {
    const auto& action = action_samples(a);
    switch (goal) {
    case LessonGoal::focus_map: return action.front == Window::map;
    case LessonGoal::focus_local: return action.front == Window::edit;
    case LessonGoal::view_yard: return view.plane == 0;
    case LessonGoal::view_house: return view.yard_mode == 1;
    case LessonGoal::view_surface: return view.plane == 1;
    case LessonGoal::focus_behavior: return action.front == Window::behavior;
    case LessonGoal::focus_caste: return action.front == Window::caste;
    default: return false;
    }
}

}  // namespace simant
