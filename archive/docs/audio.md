# Audio boundary

[D7, D9 and D10](decisions.md) use the logical-v2 launch. The original starts
with music and effects enabled but no initialized sound interface. The game
keeps one schedule even when either preference changes. Evidence comes from
`simant_recon/evidence/semantic/audio/model.json`, `export/audio.json`,
`src/sound/game_interface.c` and `docs/presentation-effects.md`.

## Audit

Class | Former model and readers | Disposition
---|---|---
a | Intro, pictures, eating, birth, fights, death, payoff and result dialogs read the session clock and event samples. | Keep their deadlines, redraws and input order. Replacement birth advances directly through both music checks. Predator deaths take the initial wait and exit before motion. Ordinary fights and electrocution still run six and 32 frames.
a | Results and payoff read `g.audio.playback.done()` to place music. | Offer the result theme at the first result poll, even on dismissal, and payoff songs 20003 and 20004 on the first two eligible polls. The DAC handles sequencing. Dialog close cancels pending cues.
b | Audio callers spend S and update state even when muted. | Keep caller draws, deadlines, temporary effect mutes and theme rotation at their [tagged sites](view-effects.md). The saved switches gate requests. Menu toggles stop music before either change of the music switch. Load stops it when restored off.
c | `Audio::advance_to`, `Playback` and the app's startup copy shared a bank pointer and a disabled/initialized mode, sample lengths, voice assignments, pitch, priority, PCM positions, note schedules, song state, elapsed time and timer phase. | Removed from core. Only `audio/` reads the bank and advances the DAC. The host renders and discards startup audio. No playback position or length crosses the boundary.
c | Initialization, pending service in pass, input and delay loops, no-op hooks and shutdown drove or described the historical driver. `mySoundIsDone` always returned true in exchange, eating, lion and birth. | No device operations or effect wait in a session. Only verification observes those calls. Shutdown belongs to the host.

`Game::audio` carries timestamped effect and song identities from the export,
stop music, queued music and sequence end. Reverse forwards to the same effect.
The model has no looping ambient requests. Rain and mower are repeated
one-shots at their logical sites.

## Would change the reference simulation

* Moving or dropping the rain, spider, antlion, Experimental tool, human,
  bird, cat, bark, fight or death rolls changes S. The cat can skip movement.
  Bark renews its deadline. `TryAntTheme` updates time and the saved index at
  the inclusive 7200-tick threshold. The first result S(2) follows exposure
  draws on immediate dismissal. These rules and artifacts remain in core.
* Isolated DOS calls exercise other historical inputs. In `AnimYellowFight`
  kind 2, the background eight-frame probe leaves tile 0x3c from 0x50.
  Immediate completion bypasses the writes and direction rolls. The live
  comparison varies music and completion at 0, 3 and 64. `YellowBirth`
  probes 1 and 310, `SimColonies` probes payoff after two polls, and
  `EndGameDialog` probes both outcomes of theme selection. Keep the isolated
  replies and the vector retry contract for `mySoundIsDone`. Removing these
  branches would lose comparison coverage. No session accepts these replies
  from audio. D9 fixes session predator deaths to the reference launch even
  with music muted. No pinned scenario changes are needed.

## Comparison

`tools/audio_sites.py` joins 170 request sites, six internal sites and five
DOS-only text warnings. Vectors still compare every raw API, argument count,
value and order, and additionally check the audible projection. The optional
`AudioTrace` retains muted calls, probes, unused words and no-ops.
`test_headless` compares that complete trace including ticks and both switches,
plus the semantic list, on each pass against independent replay. The DOS
capture has only first entries by completed step in `logical-hits.log`
(`test_audio_hits`). It has no per-pass audio log.

`test_audio_boundary` compares the complete snapshot digest, logical tick and
both RNGs after every pass in quick-views, player-ant-lion, full-loss and a
256-pass random run. It also pairs actual menu toggles around the ant-lion
passes so the saved option words match at comparison time.

The 41-case verification subset of handoff `70caec3a` covers 31,008 steps.
The pre-change and refactored scripted DAC WAV hashes match for every case.

`brood-carry`, `cheat-keys`, `cheat-map`, `colony-recruitment`, `colony-weights`,
`exchange-queen`, `exchange-spider`, `experimental-ant-lion`,
`experimental-caterpillar`, `experimental-raid`, `experimental-red-raid`,
`experimental-spider`, `experimental-subtypes`, `full-founding-flight`,
`full-house`, `full-loss`, `full-relocation`, `full-victory`,
`full-yard-controls`, `health-warnings`, `player-ant-lion`,
`player-food-and-rock`, `player-food-carry`, `player-queen-attack`,
`player-queen-victory`, `player-spider`, `quick-changes`, `quick-fast`,
`quick-normal`, `quick-slow`, `quick-tiles`, `quick-ultra`, `quick-views`,
`quick-yard`, `rain-drowning`, `rain-starvation`, `save-before-combat`,
`save-during-flood`, `spider-commands`, `tutorial-digging`, `yard-mower`.
