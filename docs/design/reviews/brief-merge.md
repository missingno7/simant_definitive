# Round 3: one design

Three fresh reviewers judged B and D in round 2 (reviews in
`D:/Prog/simant_definitive/build/design/review-2/`: `art-director.md`, `player-ux.md`,
`critic.md`; read all three in full). Two would build D, one B, each with about 65%
confidence, and all three say neither is ready as drawn. They describe the same target
from both ends, so round 3 builds that target as **one design on D's layout system**:

**D's structure, B's world.** D keeps its layout rules (they hold at every size), fixed
view tabs, type system, coloured triangles, census and end screens. It takes B's
world-first screen: the world is what the player sees, the instruments come when needed.

You may read B's screenshots (`shots-b`) and B's code (`proto-b`) for the elements named
below; redraw them in D's visual language so the result is one coherent game, not two
styles.

## Required

1. **World first.** In play the folded one-line strip (your `raid` state) is the default;
   the deck opens on Tab, on demand, or when a colony decision is in front of the player,
   and closes again. Main view at least 65% of the screen at 1920x1080 and 60% at
   1280x720 in `forage`, `home`, `raid`, `danger`, `tutorial`; state the measured shares
   in your report. Side cameras are optional previews (B's preview card as the closed
   form), not a permanent column. Remove per-pane zoom, expand and close buttons and
   anything else that looks like a window manager; one zoom control for the main view.
2. **Type and contrast.** 14 px floor at interface scale 100%, no slashed zeros,
   brighter secondary text, interface scale chosen from the resolution. No words that
   name the interface's own parts ("deck", "sheet", "camera", "Sets") in front of the
   player: use game words and name the three presets by what they do.
3. **The ant.** B's ant card with health made loud: at the eating threshold and at low
   health the card and the main view's frame react visibly. B's stacked pointer menu at
   the target ("Pick up food / Eat it", with mouse button and key), including an
   explicit Eat. One style for everything drawn near the ant. No second or third system
   for the same actions: pointer menu plus the one-line strip; no radial wheel, no
   permanent two-row legend.
4. **Scent.** B's dithered in-art fill (density follows strength, one colour per scent),
   not outlines or a wash. Check it in strong and in tiny fields.
5. **Colony controls.** Triangles shown once: when the colony panel is open the strip
   does not repeat them. Presets named. History as B's two small charts with a then/now
   table, no dual axis.
6. **Bring in from B** (as the reviewers list): menu with the world behind it and a
   Continue card with stats; log entry actions (Show me / Set behavior / Guide) and
   message times; yard patch card, strength list with Go, "Back to my ant", and the "to
   win the Full Game" counters; "N ant lengths down", "Flooded below here", "Way out N";
   Experimental picture tray and inspect card; save rows with thumbnail and score; large
   guide illustration and "Opened from Help on your ant"; "Ant chatter" as the option
   name. A world behind the end screens.
7. **Small screens are a designed tier**, not a squeeze: at 1280x720 and 1366x768 panels
   replace each other and never overlap, no text is cut off, at least three saves are
   visible, the triangles remain reachable in one action.
8. **Ultrawide** uses the width for the world; a nest view fills the screen it is given
   (fit the dug area with margin, then continue the earth, no boxed nest, no black band).
9. **Tutorial**: the lesson text must match the new controls (the original says
   "double-click"; the sequence and goals stay, the wording follows the controls), and
   the interface is revealed step by step: a lesson shows only the controls it has
   introduced so far. Show this in `tutorial` (early lesson, few controls).
10. **Icons labelled** or with visible names at 100% scale (menu, guide, sound); the mark
    at health 30 explained where it is drawn.
11. **A busy game**: add a 17th view `busy`: the surface in mid fight with about 200 ants
    of both colours, 20 followers, a dozen messages in the last minute, two warnings at
    once, a scent overlay on. It is staged from the kit's real sprites and must say so in
    your report; its purpose is to prove the design does not drown. Also show a deep nest
    (long tunnels, 60 brood) in `home` if you can stage it from kit art; say what is
    staged.

## Facts and limits (unchanged)

`BRIEF.md` and the facts in `ROUND2.md` still apply (192 patches = 154 yard + 38 house
from the kit; people leave at 25 house patches; native-renderable drawing only; integer
world scale; desktop first; mock-ups, not captures). For the house count use the number
of house patches that hold a black colony, tallied from the kit's patches, since that is
what the rule counts; note that the kit's `house_colonies` field disagrees (the
supervisor is tracing it).

## Deliverable

Work in a new directory `D:/Prog/simant_definitive/build/design/proto-e/` (copy proto-d
as the start; leave proto-d and shots-d untouched) and render with `shots.py` into
`shots-e`. Look at your own screenshots at 1280x720, 1920x1080 and 3440x1440 for every
view, and at 1366x768 and 4K for `forage` and `colony`, after the final render, and fix
what you see before reporting. Final report under 25 lines: measured world shares; what
you changed per required point; what you declined and why; what is staged; what is still
weak.
