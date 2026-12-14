#include "game.hpp"

namespace frontend {
// GiveLesson and LessonDone (tu_simtwo_78CA). Only the marker objectives
// latch an action. Window and plane tests sample the state at the poll.
void Game::teach(LessonGoal goal) {
  if (state.tutorial && (goal == LessonGoal::center_player || goal == LessonGoal::map_help ||
                         goal == LessonGoal::inspect_population) &&
      game.can(LessonAction{goal}) == Admission::allowed)
    apply(LessonAction{goal});
}

int Game::scrollPosition() const {
  double tile = world.scale * 16;
  return int(world.left / tile) + int(world.top / tile);
}

void Game::pollLesson() {
  if (!state.tutorial || !state.tutorial->given)
    return;
  auto front = std::find_if(stack.rbegin(), stack.rend(),
                            [this](int i) { return children[i].open; });
  int index = front == stack.rend() ? -1 : *front;
  using G = LessonGoal;
  auto goal = state.tutorial->objective;
  bool met = false;
  switch (goal) {
  case G::focus_local: met = index == 0; break;
  case G::focus_map: met = index == 1 && !yard; break;
  case G::focus_behavior: met = index == 2; break;
  case G::focus_caste: met = index == 3; break;
  case G::view_yard: met = yard; break;
  case G::view_house: met = mode == 1; break;
  case G::view_surface: met = !yard && world.plane == Plane::surface; break;
  case G::scroll_or_wait:
    met = scrollPosition() != lessonOrigin;
    break;
  default: return;
  }
  if (game.apply(LessonAction{goal, met}) != Admission::allowed)
    throw std::logic_error("Tutorial objective rejected at lesson " +
                           to_string(state.tutorial->number));
}
} // namespace frontend
