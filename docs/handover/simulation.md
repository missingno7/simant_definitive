# How one game runs

[Handover](README.md) · [Run the example](build.md)

An [`Engine`](../../engine/include/simant/engine.hpp) owns one private
`Simulation` and the unspent time on its clock. A client sees values and
issues commands. You can keep several games in one process. Copying an
engine makes an independent checkpoint, including any undelivered output.

The example starts a game and pins the original player body in
[`run`](../../tests/example/main.cpp). These lines assume the decoded
[`SineTable`](assets.md) and the example's `Watch` are in scope.

```cpp
Engine game(GameType::quick, {2, 12345, 305419896}, sine);
Watch watch{game.state().player.body};
watch.read(game); // Consume generation before giving the first order.
```

The first seed generates the world. The second and third initialise the
simulation and runtime random streams for play. A replay needs all three,
the same sine samples, and the same sequence of calls that change the game.
The engine reads no clock, device or filesystem.

## Follow an order from input to outcome

1. [Command admission](../../engine/src/commands.cpp) checks the current
   situation. A walk sets a destination. Other actions such as changing the
   colony's behaviour shares take effect inside `apply`.
2. [The engine clock](../../engine/src/engine.cpp) admits a step.
   [The scheduler](../../core/src/step.cpp) runs periodic feeding and
   pheromone work, then the Yard, water and creatures. A foot landing in
   the active patch can change the ants available to act later in this step.
3. Strategy precedes the surface, black nest and red nest updates.
   The player gets a health update, the game tallies the population and
   [moves the controlled ant](../../core/src/yellow_ant.cpp). Feedback,
   lessons and the outcome follow. A destination can become unreachable
   between admission and movement. Look for `OrderEnded`.
4. A relocation or payoff can suspend this sequence. The engine retains the
   phase and operands. An accepted answer resumes that step inside `apply`.
   A result is already terminal. See [handling decisions](frontend.md).

## Three ways to look at the same world

* The Yard is a grid of patches with colony strengths. The current patch
  has a detailed surface and two nests. A transfer regenerates the local
  world. Yard actors can survive it.
* Cells describe terrain, objects and occupancy. The ordered ant lists
  drive behaviour. An occupancy mark can survive its owner, and an egg can
  travel with a carrier. Counting marks won't reproduce the colony census.
* [Identity tracking](../../core/src/identity.cpp) follows the bodies as
  lists change. A player can exchange bodies without either body dying.
  See [observations and identity](observations.md) for what to keep.

Use the [architecture map](../architecture.md) for module dependencies
and the [engine reference](../engine.md#player-observable-differences)
for approved rule differences. A frontend never needs a core header.
