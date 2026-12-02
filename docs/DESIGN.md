# Chord Pool: design

## Where it sits
Chord Pool writes the progression itself. Skank Pattern plays rhythm patterns for one stab you hold,
Piano Rush plays a stab from one key, and Bassline Draft writes bass lines from chords. Chord Pool sits
upstream of all of them: its chord output can feed Tine Room or Clatter Keys, and its bass feed can
drive Bassline Draft.

## Engine (`Source/engine`, no JUCE)
- **Theory** (`Theory.h`): chords are written as scale degrees plus a family, e.g. `bVI:M`, `ii:h`,
  `V:7`. The family says what kind of chord it is; the Complexity setting decides how far up the stack
  it goes (triad, 7th, 9th, 11th/13th). Names come out as `Fmaj9` and `bVImaj9`.
- **Pools** (`Progression.cpp`): six genre pools, each a list of 2- and 4-chord templates plus
  idiomatic substitutions (tritone sub on Liquid Jungle, sus swaps, iv for ii-half-diminished and so on).
- **Writer**: seeded (xorshift) so the same seed, pool and locks always give the same progression.
  It picks a template, tiles it to the length (two-chord vamps hold each chord for two bars at 4 and 8
  bars), writes a different second half for most 8-bar phrases, applies substitutions at 30% (never to
  the first chord), and keeps locked slots.
- **Voicing** (`Voicing.cpp`): for each chord it tries every inversion and four octaves of the Spread
  shape (close, drop-2, drop-2-4, root underneath) and picks the one with the lowest cost:
  `0.6 x distance from the register + VoiceLead x semitones moved + (1 - VoiceLead) x 4 x inversion`,
  plus a penalty if the register drifts more than 7 semitones. Movement is nearest-note matching both
  ways, so chords with different voice counts compare fairly. On the 8-chord test progression voice
  leading cuts total movement from 166 to 43 semitones.
- **Engine** (`Engine.cpp`): sample-accurate, no allocation in `process()`. One chord sounds at a time;
  every note-on is counted per channel so a stop, setting change or transport jump never leaves a
  hanging note. Held Key steps through on each press; Rhythm runs a 16th-note clock (host ppq, or an
  internal clock from the key press) and plays the rhythm's `X` hits for the `-` hold length x Gate;
  Follow Host changes chord on each bar line, comes in with the current bar's chord when the host starts
  mid-bar, and keeps common tones sounding through the change. Strum offsets the chord voices (not the
  bass feed). The bass feed sends the root in the chosen octave, or the root plus the chord's other
  tones in close position so a bass plugin can read the quality.

## Plugin (`Source/plugin`)
- Parameters live in an APVTS; the progression, seed, theme and UI scale are saved alongside.
- A 20 Hz message-thread timer watches Pool/Length (rewrite unlocked chords) and the voicing
  parameters (re-voice). The voiced progression is handed to the audio thread through a spin lock with
  a try-lock on the audio side.
- Editor: chord cards (audition, drag to reorder, lock, right-click swap), a voice-leading view that
  draws every voice's path, four panels, an on-screen keyboard, and Drag Out Clip (external file drag).
- Four themes that change rendering, not just colour: Night Bus (frosted glass cards, glow), Canopy
  (carved wood tags, leaf backdrop, rubber knobs), Flyer (halftone, sticker cards with hard shadows,
  flat disc knobs), Dub Plate (vinyl grooves, round label cards, bakelite pointer knobs). 75 to 150% size.
- `PreviewKeys.h`: a small two-operator FM keys voice with tremolo, only for hearing the chords.

## Tests
`tests/EngineTests.cpp` (run by CTest in CI) covers chord parsing and naming, every pool token, the
writer's determinism, variety, locks and text round trip, voicing pitch content, register, root
position, inversion lock, spread width and the voice-leading reduction, and the engine's three trigger
modes with sample positions, legato common tones, host start mid-bar, loop jumps, bass feed notes and
channels, strum timing, setting changes closing notes, bypass, audition and clip rendering, plus preset
round trips. `tools/Snapshot.cpp` (built with `-DCHORDPOOL_BUILD_SNAPSHOT=ON`) renders the theme
screenshots and smoke-tests the processor and the built VST3.
