# Audio

The simulation emits [AudioRequest](../engine/include/simant/audio.hpp)
values for effects, music and stopping music. Each request carries the
audio tick and a named `AudioCue`. The [backend mapping](../audio/include/simant/cues.hpp)
selects the original SOUND record. Drain the queue with `Engine::take_audio()` and preserve
order within a tick. Music and effects have separate gates. Changing the
music preference stops the song on either transition.

The simulation owns every gameplay draw. A spider feeding on the
ten-tick boundary rolls for sound and conditionally for pitch, even
when muted. An antlion catching an ant rolls once before removal.
Barking tests a strict deadline and rolls the next delay on admission.
Playback supplies no timing or randomness to the game.

[Playback](../audio/playback.hpp) owns voice assignment,
sample positions and song sequencing. The [mixer](../audio/include/simant/mixer.hpp)
uses decoded samples to produce audio. A client can discard all audio
without changing the game's continuation. See [the playback tests](../tests/playback.cpp)
for priority, age, release, completion and preference handling.
