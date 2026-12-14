# Start a frontend on the public API

[Handover](README.md) · [Build and link](build.md)

Link `simant_engine`. Include `<simant/engine.hpp>`. Give one owner of the
game responsibility for input, time and output delivery. Views can share
the resulting values. Keep camera, hover, selection for inspection,
translation, sound devices and presentation clocks in your client.

## One turn of the loop

1. Construct the game with [decoded sine samples](assets.md). Drain all
   three queues immediately. Build the first views from `state()`,
   `plane()` and `individuals()`.
2. Convert input to domain locations or current IDs. Use `can` for available
   actions and `apply` for the chosen command. Each accepted command may
   produce output immediately. [Refresh and drain](observations.md) again.
3. When play may proceed, pass logical elapsed ticks to `advance`. Split at
   input boundaries. Refresh after each batch, including interruptions.
   Draw as often as you like between changes.
4. Check `pending()` **before** treating `over()` as final. Present the
   decision and wait for an answer. Don't accumulate host time while waiting.

The [example](../../tests/example/main.cpp) uses one direct step between
two commands so you can see an order in progress.

```cpp
issue(game, Recruit{RecruitCount::five});
issue(game, game.default_action({Plane::surface, 82, 15}, Intent::travel));
if (!game.step()) throw std::runtime_error("Opening step interrupted");
watch.read(game);
```

For interactive play `step() == false` may mean idle pause, an interrupted
step or game over. A paused ant with a movement order can still advance
the **whole** world. Let the engine test admission. If your own menu freezes
time, withhold elapsed ticks. `SelectTarget` is an optional targeting mode
that saves pause and affects commands. Cancel with `SelectTarget{Selection::none}`.

At the [desktop pace](../frontend.md#playing), accumulate 54.63 logical
ticks per second, keeping fractions locally. `advance(ticks, Engine::normal)`
spends nine ticks per step and retains credit. A smaller positive interval
speeds up play. The return value counts completed steps. An interrupted
step has already spent its interval. Never pay for it again.

## Handling decisions

Here `choice` is the player's chosen patch, if any. This function consumes
one answer. Its caller owns output delivery and asks again if necessary.

```cpp
#include <simant/engine.hpp>
using namespace simant;

Admission answer(Engine& game, Decision shown, std::optional<Patch> choice) {
    if (shown.kind == Decision::Kind::relocation) {
        if (!choice) throw std::invalid_argument("Choose a surviving black colony");
        return game.apply(Relocate{shown.id, *choice});
    }
    return game.apply(Acknowledge{shown.id});
}
```

Use `can(Relocate{shown.id, patch})` to enable destinations. Keep the ID
you actually displayed. A stale answer cannot resolve a later decision
within the game. Refresh on refusal. On success, drain again and recheck
`pending()`. A payoff resumes play, a result leaves the game over.
A `Payoff` event alone need not require an answer.

## Add scenarios as needed

* Full Game starts with a founder. See [the automated player](../../tests/clients/play.cpp)
  for opening a nest, digging and founding. `Engine::practice_colonies`
  starts a populated Full Game exercise.
* Tutorial progression belongs to the engine. When `tutorial->given` is true,
  report the requested focus, view or scroll condition with
  `LessonAction{goal, active}` before each step, including false. Report
  centering, map help or population inspection once when performed.
  Let the engine evaluate movement, health and other simulation goals.
* Experimental play accepts [cell strokes](observations.md). A new game
  replaces the identity namespace and discards queued outputs. Clear your
  own stale IDs, prompts, positions and pending input on replacement.
