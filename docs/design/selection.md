# Interface design: how the direction was selected

Phase 4 and 5 of the owner's direction of 2026-12-12 (decision D6). The outcome is the
design in `design/prototype/`; this page records how it was reached and what is still
open. All screens judged here were mock-ups: web pages rendered by headless Chrome
(`tools/shots.py`, seven sizes from 1280x720 to 3840x2160) over real world renders,
original art, game text and numbers from the design kit (`tools/design_kit.py`), with
some moments staged. None is a screenshot of a running game.

## Process

| Round | Material | Reviewers (none built a design) | Result |
|---|---|---|---|
| 1 | Four directions, 15 views each: A "Ant Farm" (paper field guide, side rails), B "Six Legs" (full-bleed world, floating HUD), C "Backyard" (map-first survey look), D "Observatory" (several live views, instrument deck) | art director, player UX, veteran of the original | B, A, D, C / B, D, A, C / D, B, A, C. C rejected by all three as a tool; A behind B for all three. B and D continue |
| 2 | B and D revised, 16 views | art director, playtest UX, sceptical critic (fresh) | D, B, D at about 65% confidence each; all three: neither ready. Same target described from both ends: D's layout system, B's world-first screen |
| 3 | One merged design on D's layout, 17 views including a staged busy fight | art director, first-time-player researcher (fresh) | both: ready after the listed fixes; the frame is accepted |
| 4 | The listed fixes, 18 views; one further pass on the scent overlay | supervisor only, on three screenshots | selected |

The reviews and the briefs are in `docs/design/reviews/`.

## The selected design

- **Frame.** A top bar (menu, game and goal, the current warning with "Show me",
  Messages, Records, the view tabs Surface / Black nest / Red nest / Yard, pause and four
  named speeds, Guide, Sound), the world edge to edge, and a one-line strip at the
  bottom (ant card with health, followers, recruit and release, alarm scent, exchange, a
  colony summary, "Colony"). One panel at a time docks on the right (Colony, Records,
  Messages, Guide, Property, Pause); nothing overlaps.
- **The world gets the screen**: about 84% of it unobstructed at 1920x1080 and 76% at
  1280x720 in play, measured in the prototype.
- **Acting**: a menu at the pointer names the target and offers the verbs with mouse
  button and key (Pick up, Eat, Dig, Drop, Attack, Enter the nest). The player's ant has
  brackets and a "YOU" tag; followers have corner brackets.
- **Colony**: the two triangles with the set point and the colony's actual split, named
  presets, census of both colonies.
- **Other views**: nest previews and an overview map as small cards that fold; scent
  overlays as a stepped tint under the sprites, off by default; the property with Yard,
  House, Strategic map and Colony map, a patch card and colony strength; tutorial with
  controls revealed lesson by lesson; guide, log with "Show me", saves with thumbnails,
  end screens.
- **Scaling**: world art at integer scales, independent of the interface scale, which is
  chosen from the resolution.

## Open after selection

- Round 4 was not seen by independent reviewers; the first native screenshots are.
- Scent: scented soil shifts toward grey-green, weak and medium steps are close, pockets
  inside a field get a dotted rectangle. To be tuned in the native renderer.
- At 1280x720: the cards cover 12% of the view (the limit set), the yard picture crops
  the house's left edge, Records and Colony scroll.
- Not shown in any screenshot: the red nest as main view, the guide's contents page, the
  tutorial's lesson list.
- Keys beyond the original's (1 2 3 4 0, X, P) are the designers' proposals.
- The kit's `house_colonies` field disagrees with the tally of house patches holding a
  black colony in the same state (4 against 7); to be traced before the property view is
  built.
- The tutorial's wording changes with the controls ("double-click"); sequence and goals
  stay.
