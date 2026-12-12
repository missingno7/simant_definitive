# Round 4: fixes before implementation

Two fresh sign-off reviewers judged `shots-e` (reviews in
`D:/Prog/simant_definitive/build/design/review-3/`: `art-director.md`, `new-player.md`;
read both in full, including the non-blocking lists and the keep-as-is lists). Both say:
**ready after the listed fixes.** The frame is accepted and must not change: top bar,
bottom strip, one panel at a time, YOU brackets, pointer menu, edge pointers, triangles
with set/now markers, serif game voice, chatter bubbles, log, pause panel, guide page,
continue card.

Fix every blocking problem of both reviews, and the non-blocking ones that are cheap.
The blocking ones, merged:

1. **Scent.** The dither over sprites turns half the world into noise. Draw scent
   **under** the sprites as a flat tint per tile in a few stepped strengths, with a thin
   contour at the field's edge; never over rocks, ants, food or brood. Give black ants a
   light keyline so they can be counted on any ground. Scent is **off by default** in
   play views; show it on in `forage` and in `busy`. In `busy` the black ants must be
   countable at 1280x720.
2. **Followers.** A mark that survives a crowd (small yellow corner brackets or a dot
   under the ant, your choice), named by the follower pill, shown on the minimap. `busy`
   must draw the 20 followers its pill states.
3. **Small screens drop nothing.** At 1280x720 and 1366x768 no control or reading is
   removed: panels scroll with a visible affordance; the behaviour/caste summary, the
   "now" readings, the score breakdown, the Glossary button, the full strength list and
   the word "followers" stay reachable; no truncated captions ("17 br..."); the map and
   nest previews collapse to a small labelled toggle the player can reopen, and stay
   available (docked) while a panel is open; an edge pointer is never clipped.
4. **Previews and map** take less of the world: at 720p they must not cover more than
   about 12% of the main view when open.
5. **Controls explain themselves.** Draw the tooltip design once (in `forage`: the
   pointer resting on "Exchange", tooltip "Swap bodies with the ant you point at  X").
   Keep the original's word "Exchange". "Shift 2", not a glyph; key caps must not look
   like counts ("+5" with a separate key cap "1" is read as 51: separate label and key
   visibly). A disabled control states why on hover; show one.
6. **Things under the pointer are named.** The pointer menu has a header naming the
   target (Egg, Larva, Pupa, Food, Red soldier, Rock...). Add a minimap legend. In `home`
   the brood count line ties to the objects (same icons).
7. **Menu and end screens.** No hard black slabs: the logo and the original
   illustrations are matted into the layout (the world behind, a frame or vignette that
   belongs to the game), art centred, caption next to the art, no element crossing a
   column boundary, defeat gets the history chart, "Try again" is primary on defeat.
8. **Yard and house.** The picture fills the stage at the largest integer scale that
   fits and the remaining margin is the game's own ground colour or the world, not
   black; one view switcher (the top bar's "Yard" opens the property; inside it Yard /
   House / Strategic map / Colony map, with a one-line caption saying what each shows);
   the patch badge explained; no empty hole in the Property panel. Show the Strategic
   view in one extra view `strategic`.
9. **Experimental** shows one consistent state (one tool selected, its cursor, no
   contradictory card); tool icons readable at 720p with labels.
10. **Always visible**: a Records button, "Back to my ant" whenever the view has left the
    ant, and show the Find menu open once (in `raid`: My ant, Black queen, Red queen,
    Spider).

Staged content is still allowed and must be listed. `BRIEF.md` and the facts in
`ROUND2.md` still apply.

## Deliverable

Continue in `proto-e`; render into `shots-e` (overwrite; the supervisor has kept the
round-3 shots). After the final render look at every view at 1280x720 and 1920x1080 at
full size, and `forage`, `busy`, `home`, `yard` at 3440x1440 and 1366x768, and fix what
you see before reporting. Report under 25 lines: per point what you did, what you
declined and why, what is staged, what is still weak, and the measured main-view share
in `forage` and `busy` at 1080p and 720p with previews open.
