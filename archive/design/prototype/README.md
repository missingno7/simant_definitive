# Selected interface design (prototype)

The design chosen in `docs/design/selection.md`, as the web-page mock-up it was reviewed
in. It is a specification by example for the native frontend, not part of the game: it
does not simulate anything, and several moments in it are staged.

It needs the design kit, which holds original game art and is therefore not in git:

```
python tools/design_kit.py            # writes build/design/kit/ from the original files
```

Copy this directory to `build/design/proto-e/` (it reads `../kit/`), then render every
view at seven sizes with headless Chrome:

```
python tools/shots.py build/design/proto-e build/design/shots-e
```

`tables.js` (`window.CELL_COLOURS`: the mean colour of each 16x16 terrain tile of the yard
and house tile sets, six hex digits per tile code, used by the overview map) is derived
from the original art and is not in git. The overview map does not draw without it; it
has to be regenerated from the kit's art before rendering.

Views are listed in `manifest.json`. Drawing is restricted to what the native renderer
can do: flat fills, borders, rounded rectangles, text, images at integer scale, simple
gradients and soft shadows.
