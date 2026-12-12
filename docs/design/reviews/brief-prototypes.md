# Prototype brief (common to every design direction)

You are the designer and builder of ONE design direction for SimAnt Definitive, a modern
native version of Maxis's 1991 simulation game SimAnt. Your direction is named in the
message that sent you here. Independent reviewers who have not seen your work or your
reasoning will judge rendered screenshots of it against other directions built by other
designers. You do not see the other directions and must not look for them.

## What the owner wants (verbatim)

"Imagine that the original Maxis developers are creating SimAnt today for modern desktop
computers. The result should feel like a professionally designed contemporary simulation
game, retaining the original game's mechanics, personality, depth, educational value, and
recognizable identity. It should not feel like an emulator, a DOS application inside a
modern window, a debugging tool, or a collection of reconstructed legacy dialogs."

"Avoid placeholder-looking interfaces, duplicated controls, arbitrary color choices,
inconsistent spacing, nested dialogs, and unnecessary window chrome. Use modern typography
and coherent visual hierarchy."

"Use real game states, original artwork and actual game content in the prototypes. I want
to evaluate how the game would actually look and feel during play, not just abstract UI
mockups."

"Desktop is the primary target for now. I don't want touch support to constrain the
desktop experience or drive interface decisions prematurely." (Keep touch in mind only
where it costs nothing. Ignore the touch columns, the 48-pixel minimums and screen 30 of
the design document.)

The frontend may show any number of live views at once (surface, both nests, yard, house,
inspectors). Rendering is passive; no design decision is constrained by the engine.

## Read first

1. `D:/Prog/simant_definitive/docs/design/player-experience.md`: sections 1 to 6, in
   section 7 "Common ground" and ONLY your own direction, and section 8. Your direction's
   brief is a starting point, not a specification: you are the designer. Improve on it
   wherever your own screenshots show it is wrong, and say what you changed and why.
2. `D:/Prog/simant_definitive/build/design/KIT-NOTES.md` and
   `build/design/sample/index.html`: how to load the kit.
3. Look at real material before designing: open several
   `build/design/kit/states/NAME/world-*.png`, `yard.png`, `house.png`, and browse
   `build/design/kit/art/` (1,792 original pictures: creatures, portraits, card pictures,
   icons) with `art/index.json`. The rejected current interface is in
   `build/review/sheet1.png` .. `sheet4.png`: that is what the owner does not want.

## The kit (real game data; never copy it elsewhere)

`build/design/kit/` (relative to `D:/Prog/simant_definitive`):
- `kit.js`: include with `<script src="../kit/kit.js"></script>` from your prototype
  directory, then `SimAntKit.state(name)`, `SimAntKit.content`, `SimAntKit.commands`,
  `SimAntKit.art`, `SimAntKit.url(path)`. Works from `file://`.
- 14 real states from whole games: `quick-early`, `quick-late`, `full-early`,
  `full-colonies`, `full-late`, `full-loss`, `flight`, `experimental`, `fight`,
  `tutorial`, `rain`, `red-nest`, `brood`, `house`. Each has `state.json` (player ant,
  both colonies, allocation, history series, score with components and rating, yard
  patches, creatures, messages, command availability, grids as `[x][y]`), `scents.json`,
  and world renders at one screen pixel per art pixel: `world-surface.png` (2048x1024,
  128x64 tiles of 16 pixels), `world-black-nest.png`, `world-red-nest.png` (1024x1024),
  each also split into `-ground.png` and `-actors.png` (transparent), plus `yard.png` and
  `house.png` (513x256, the original isometric property).
- `content.json`: every text of the game, resolved: tutorial lessons, 53 information
  cards with pictures and links, glossary, messages and balloons, warnings, ratings,
  end-of-game texts, names of castes, behaviours, activities, tools. Take all game text
  from here at run time; write your own words only for new interface labels.
- `commands.json`: the player's commands grouped by purpose, with parameters.
- If a moment you need is not among the 14 states, compose it honestly from kit data and
  art (for example place original sprites from `art/` on a world render) and list in your
  report which screens are composed rather than captured.

## Rules of the craft

- World art is pixel art: draw it only at integer scales (1x, 2x, 3x, 4x) with
  `image-rendering: pixelated`, never blurred or fractionally scaled. Interface scale is
  independent of world scale.
- Interface typography is modern: Inter 4.1 is at `C:/tools/fonts/inter-4.1/files/`
  (`InterVariable.ttf`, static files in `web/`); Fraunces, Rubik, Barlow Condensed, IBM
  Plex Sans and Mono are under `C:/tools/fonts/google-fonts-ofl/`. Load them with
  `@font-face` from `file:///C:/tools/fonts/...`. Use no other font files and no network.
- The winner is implemented natively with our own drawing code (no browser, no web view,
  no game engine). Use only what such a renderer does well: flat fills, borders, rounded
  rectangles, text, images, simple linear gradients, soft shadows, opacity, clipping.
  No backdrop blur, no CSS filters, no SVG filter effects, no web components or
  frameworks, no external libraries. Plain HTML, CSS and JavaScript.
- Icons: draw simple consistent vector icons yourself (inline SVG paths) or use the
  original art where it carries identity. No emoji, no icon fonts.
- No window chrome, no nested dialogs, one home per function, at least 60 percent of a
  play screen is world. The design document's principles 1 to 6 and 8 to 10 apply.
- It must look like a finished game, not a wireframe: real numbers, real text, real art,
  deliberate spacing on a consistent grid, a restrained palette with stated roles.
- Responsive: the same page must lay out properly from 1280x720 to 3440x1440 and at
  3840x2160 with device scale 2. Nothing may overflow, overlap or be cut off.

## What to build

One prototype in `D:/Prog/simant_definitive/build/design/proto-LETTER/` (LETTER is given
in your message): `index.html` (plus your own css/js files) and `manifest.json`.
`index.html?view=NAME&state=STATE` shows one moment. It should be a working page, not a
picture: the world pans by dragging and zooms in integer steps, the allocation triangles
drag, panels and menus that your design has open and close, the state switches by query.
It does not simulate the game.

Views required in `manifest.json` (the numbers refer to section 8 of the design document;
choose the kit state that fits best):

| view name | moment |
|---|---|
| `menu` | 1: first launch, game selection, one saved game present |
| `forage` | 5: surface play, the ant and followers, food in view, a scent overlay on |
| `home` | 6: the black nest with queen, brood and food |
| `danger` | 7 or 8: spider or rain, health low, a warning showing |
| `raid` | 11: fighting near or in the red nest |
| `colony` | 14: a manual correction of behaviour, with caste, census and black against red readable in the same frame |
| `history` | 15: four history series with a readout, and the score with its components |
| `yard` | 17: the property with colonies, stored queens, a mating flight being placed |
| `house` | 20: inside the house |
| `experiment` | 21: Experimental tools in use |
| `tutorial` | 3 or 4: a lesson in progress with the thing it points to |
| `guide` | 23: the encyclopedia on a real card with a glossary word open |
| `saves` | 24: saving and settings |
| `victory` | 25 or 27: a won game with rating, score and the game's history |
| `defeat` | 26: a lost game |

## How to work

Render with the headless tool; it opens no window on the desktop:

```
python -B D:/Prog/simant_definitive/build/design/shots.py D:/Prog/simant_definitive/build/design/proto-LETTER D:/Prog/simant_definitive/build/design/shots-LETTER
```

It writes every view at 1280x720, 1366x768, 1920x1080, 2560x1440, 3440x1440, 1280x1024
and 3840x2160@2x, plus contact sheets. **Look at your own screenshots** (read the PNG
files) at 1920x1080 and at the smallest and widest sizes, criticise them as a demanding
art director would, and fix what you see: misalignment, cramped or empty areas, weak
hierarchy, unreadable text over the world, colours without a role, anything that looks
like a web page or a developer tool rather than a game. Do at least three full
render-and-revise rounds; stop when another round would not visibly improve it.

Do not open a browser window on the visible desktop, do not start servers, do not leave
processes running. Write only inside your `proto-LETTER` and `shots-LETTER` directories.
Do not read other `proto-*` or `shots-*` directories.

## Final report (to the supervisor)

Under 25 lines: the prototype path; what you changed from the direction's brief and why;
which views are composed rather than captured; what you consider its strongest and
weakest screens; what you would need from the game (data or art) that the kit lacks; and
anything in it that a native renderer would find hard.
