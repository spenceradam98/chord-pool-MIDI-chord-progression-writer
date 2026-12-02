# Chord Pool

A chord progression writer (MIDI utility) for garage, jungle, rave, dub and electrofunk.
Pick a key and a genre pool, and Chord Pool writes a progression you can audition, reorder,
lock and regenerate. Voice leading keeps the chords close together so they glide rather than
jump. It plays the chords from a held key, on a rhythm, or following the host's bars, drags out
as a MIDI clip, and can send each chord's root on a second channel to drive Bassline Draft.

![Night Bus theme](docs/screenshots/theme-night-bus.png)

## Formats
- VST3 + Standalone on macOS and Windows, AU on macOS, plus an AU MIDI FX build for Logic's MIDI FX slot.
- In a VST3 host it loads as an instrument with MIDI out: route its MIDI output to the track that
  plays your keys (Tine Room, Clatter Keys, any synth). The Preview switch gives it a built-in keys
  sound so you can hear it on its own (on by default in the standalone app).

## Controls
| Section | Control | What it does |
|---|---|---|
| Harmony | Key | Tonic. Minor pools name the minor tonic; Rave Piano names the major tonic. |
| | Pool | 2-Step Garage, Liquid Jungle, Rave Piano, Hardcore Minor, Dub Vamp, Electrofunk. Changing it rewrites the unlocked chords. |
| | Length | 2, 4 or 8 bars, one chord per bar. |
| | Complexity | Triads, 7ths, 9ths or 11ths (13ths on major and dominant chords). |
| Voicing | Voice Lead | Low: root-position blocks. High: each chord picks the inversion and octave that moves the voices least. |
| | Spread | Close, drop-2, drop-2-4, then wide open with the root underneath. |
| | Register | Where the voicings sit. |
| | Inversion | Lock every chord to root, 1st, 2nd or 3rd inversion. |
| Play | Trigger | Held Key (each press plays the next chord), Rhythm (hold a key, chords play on the rhythm in time), Follow Host (chords change on the bar while the host plays; common tones are held through the change). |
| | Rhythm | 10 patterns: Whole Bar, Halves, 2-Step Push, Garage Stabs, Rave Stabs, Offbeat Pump, Liquid Comp, Anticipate, Dub Hold, Funk 16ths. |
| | Gate, Velocity, Strum, Key Velocity | Note length, level, low-to-high strum up to 40 ms, use the held key's velocity. |
| Output | Channel | MIDI channel for the chords. |
| | Bass Feed | Off, Roots or Chords on the Bass channel (root first, in the Bass Octave) for Bassline Draft. |
| | Host Sync, BPM | Follow the host's tempo and bar, or run on the internal tempo. |
| | Preview, Level | Built-in keys sound. |

**Chord cards:** click to audition, drag to reorder, click the lock corner to keep a chord when you
regenerate, right-click for the pool's other chords (picking one locks it).
**Regenerate** writes a new progression (locked chords stay). **Drag Out Clip** drags the progression
into the DAW as a .mid (click it to reveal the file).

## With Bassline Draft
Set Bass Feed to Roots (or Chords) and Bass channel to 2. In the DAW, send Chord Pool's MIDI to
Bassline Draft's track filtered to channel 2, and to your keys on channel 1. Bassline Draft then
plays its bass style over the progression.

## Building
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
JUCE 8.0.4 is fetched automatically (or pass `-DJUCE_DIR=/path/to/JUCE`). GitHub Actions builds the
macOS universal `.pkg` and the Windows `Setup.exe` and publishes them as a Release from `main`.

See [docs/DESIGN.md](docs/DESIGN.md) for how it works.
