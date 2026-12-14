# Commands, outputs and identity

[Handover](README.md) · [Public example](../../tests/example/main.cpp)

## Ask, apply, observe

A [`Command`](../../engine/include/simant/commands.hpp) is a variant.
`can` is a pure query. `apply` checks again and returns an `Admission`.
A refusal leaves the state and queues unchanged. The example treats a
refused scripted input as an error. A UI can explain the reason instead.

```cpp
void issue(Engine& game, const Command& command) {
    const auto admission = game.can(command);
    if (admission != Admission::allowed)
        throw std::runtime_error("Command refused, Admission " + std::to_string(int(admission)));
    if (game.apply(command) != admission)
        throw std::runtime_error("Admission changed between can and apply");
}
```

An accepted `PickUp` may still find an empty cell. Match `OrderEnded` to
the active ant order and read its `outcome` and final `goal`. For attacks
and food requests, pass the target ID at issue. The simulation owns
subsequent targeting. Reissuing by ID every step changes the order.

In Experimental mode send an ordered, nonempty stroke on one plane. For a
continuation send the last processed cell followed by at least one new
sample and set `continuation = true`. The first cell is context only.
A changed cell applies the tool. Scent and kill also apply on every held
sample, even a repeat. Don't deduplicate the input. Save your own pointer
state separately or start a fresh stroke after loading.

## Drain once and share

| Call | What to keep |
| --- | --- |
| `take_events()` | Step, subject, place and typed [payload](../../engine/include/simant/events.hpp). For combat, `Fight::opponent` can outlive the opponent. |
| `take_transitions()` | Ordered lifetime, position, activity, form and control changes. One ID may appear several times in one step. |
| `take_audio()` | Ordered requests, even in a silent client. See [playback](presentation.md#audio). |
| `pending()` | A persistent decision, independent of delivery. [Answer by ID](frontend.md#handling-decisions). |

Each `take_` empties just its own queue. Commands can share a step number.
Keep emission order within each queue. Drain after construction and at
each input or time boundary. Distribute those batches to all readers.
An empty queue after loading is normal. Rebuild views from current state.

## Follow the ant or follow the player

[`Watch::read`](../../tests/example/main.cpp) seeds its position from
`created` and checks every path segment, including a multi-step batch.

```cpp
if (change.change == Change::created) position = change.to;
if (change.change == Change::moved || change.change == Change::relocated ||
    change.change == Change::changed_plane) {
    if (position != change.from)
        throw std::runtime_error("Missed a segment of the ant's path");
    position = change.to;
}
```

Interpolate only `moved`. Snap on relocation or a plane change. Rebuild
local views on `regenerated`, whose endpoints are patches. Zero ID means
no subject. A body can change caste or carrier without changing ID.
`removed` retires it. Don't recover an ID by searching its old location.

An exchange releases one body and gives control to another. Keep the
pinned `IndividualId` for an inspector. Read `state().player.body` again
to follow the player. `individual(id)` may be empty. See the [tracker](../../tests/clients/tracker.cpp)
and [identity rules](../engine.md#identity-registry) for other transitions.

## Choose a snapshot

[Observations](../../engine/include/simant/state.hpp) are owned values.
Read them together before the next mutation.

* `inspect(at)` reads one local cell. `plane(which)` gives the full surface
  (128 × 64) or a nest (64 × 64), indexed by `y * width + x` from zero.
  Both return empty for the Yard. Use `yard()[x][y]` for its 12 × 16 patches.
* A cell can have a creature and an ant. Use `individuals()` for overlapping
  or carried bodies and the spider. Yard motion coordinates differ from
  patch indices.
* `state().black` and `state().red` include census and live values.
  `statistics().history` contains up to 63 chronological scoring samples.
  `retained_history` includes all 64 entries with initial zero padding.

## Save a boundary

After draining, `save()` returns bytes even with a decision outstanding.
Undelivered output raises `std::logic_error`. Keep the current game until
`Engine::load(bytes, sine)` succeeds. The example checks the returned
`LoadError` alternative and compares the re-encoded bytes. The client
handles disk I/O. See [persistence](../engine.md#persistence) for native
validation and [DOS import](../engine.md#dos-import) for legacy files.
