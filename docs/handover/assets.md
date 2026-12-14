# Load original assets

[Handover](README.md) · [Replace presentation](presentation.md)

Supply your own game files. Keep them and decoded outputs outside version
control. Each database uses a matching `.NDX` and `.DAT` in one directory.
Keep the two editions' directories separate. Both have a `SHARED` database.

## Supply the simulation input

The only external asset the engine constructor needs is `SineTable`,
64 signed 16-bit samples from DOS `SHARED`. Use the same values on load.
Substituting computed samples or zeroes can change play and break save
compatibility. For in-process decoding link `simant_resources` alongside
`simant_engine`.

```cpp
#include <simant/decode_content.hpp>
#include <simant/engine.hpp>
using namespace simant;

Engine start(const std::filesystem::path& dos) {
    const auto shared = resources::read_database(dos, "SHARED");
    const auto sine = resources::decode_sine(shared);
    return Engine(GameType::quick, {2, 12345, 305419896}, sine);
}
```

The [example](../../tests/example/main.cpp) instead reads the output of
[a separate decoder](../../tests/resources/client_sine.cpp). Once you have
that file, you can run the executable without either game directory.
See [build instructions](build.md).

## Add content selectively

| Need | Input and public operation |
| --- | --- |
| Messages, lessons and articles | `resources::decode_content(shared, graphics)` with DOS `SHARED` and `HCEGANT` databases. Use `information_card(*content, id)` for article text and links. |
| Original sound | Read DOS `SOUND`. Pass the resulting database to [`audio::Bank`](../../audio/include/simant/mixer.hpp). |
| Windows menus, ribbons and messages | [windows_content.hpp](../../resources/include/simant/windows_content.hpp) exposes `read_windows_content(windows)`. Use `read_registration(windows)` only for the local introduction. |
| Windows Help | `resources::read_winhelp(windows)` from [winhelp.hpp](../../resources/include/simant/winhelp.hpp). Links index the returned UTF-8 topics. Resolve picture runs with `art.help(run.value)`. |
| Graphics and bitmap fonts | [`Artwork`](../../resources/include/simant/artwork.hpp) loads both editions together. See the [complete file list and path defaults](../windows-interface.md#loading-the-artwork). |

DOS string lists retain original encodings. Decode for your chosen text
system. Use the [event key table](../engine.md#events-and-decisions)
and `<simant/event_content.hpp>` for prompts, advice, speech and ratings. `PictureKey::none` means text only.
Report `resources::Error` with its path and reason. A missing required file
or identity is an installation or content error.

## Ask for artwork by meaning

```cpp
#include <simant/artwork.hpp>

const simant::resources::ArtFrame& surface_button(
    const simant::resources::Artwork& art, bool down) {
    return art.at("button.view.surface").at(down ? 1u : 0u);
}
```

Construct `resources::Artwork art(dos, windows);` once. The default
constructor reads `SIMANT_ASSETS` and optionally `SIMANT_WINDOWS_ASSETS`.
Keep it alive for all borrowed references. Query `art.font("font.game.4")`,
`art.illustration(resources::illustration_id(key))` or `art.card(article)` for other content.
`art.source(name)` reports which colour policy the mapping chose.

Each frame has top-down straight RGBA pixels. Add `dx, dy` to the anchor
once before scaling. For cursors these include the negative hotspot.
Apply any `invert` mask to the destination. Follow the [state order](../windows-interface.md#mapping)
for each identity. Two frames might be normal and pressed, or alternative
poses. [WorldPictures](presentation.md#use-original-frames-in-another-renderer)
handles world selection without a drawing dependency.
