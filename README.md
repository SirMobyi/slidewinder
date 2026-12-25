# Slidewinder

A harmonica instrument for Ableton Live and other VST3 hosts on macOS. It plays recordings of real reeds, has a panel you can play with the mouse, and needs no login or internet connection.

![Slidewinder panel with a C chord playing](docs/panel.png)

**[Hear the demo (34 seconds)](docs/demo.mp3)**: Clean chromatic with a slide trill, Old Hindi film solo, Chicago bullet mic, Psy lead, Tremolo folk.

## What it does

- **Two harps.** A Hohner Super 64 chromatic and a Hohner Special 20 blues harp, each with a softer and an accented set of recordings.
- **A panel that shows the harmonica.** Click any blow or draw note. Holes light up when MIDI plays, and sharps push the slide in.
- **A working slide.** It raises everything you hold by a semitone. Automate it for trills. Hole 12 draw goes to D, as on a real chromatic.
- **Raga mode.** 31 ragas and scales with any Sa. The panel dims notes outside the raga and shows the ascent and descent. *Snap* moves wrong notes to the nearest right one. *White keys* lets the white keys walk up the raga.
- **Sargam note names.** `S r R g G M m P d D n N`, or C D E.
- **Player controls.** Attack, release, air, scoop, hand cup, vibrato depth and rate, double reed.
- **Amp and space.** Mic drive, tempo-synced echo, room.
- **11 presets.**

![Raga mode: Hindolam with Sa on D, notes outside the raga dimmed](docs/raga.png)

| Slide in | Presets |
|---|---|
| ![Slide in, notes a semitone up](docs/slide-in.png) | ![Preset menu](docs/presets.png) |

## Install

Needs macOS 11 or later, Apple silicon or Intel.

1. Download [Slidewinder-VST3-macOS.zip](download/Slidewinder-VST3-macOS.zip) and unzip it.
2. Open Terminal, type `bash ` with a space after it, drag `install.sh` in and press Return.
3. In Live, open Settings > Plug-Ins, turn on the VST3 system folder and rescan.
4. Drag Slidewinder from Plug-Ins onto a MIDI track.

The plugin has no Apple developer signature. The script copies it to `~/Library/Audio/Plug-Ins/VST3`, clears the download flag on that one plugin and signs it locally. To uninstall, delete `Slidewinder.vst3` from that folder.

## Playing it

| Input | Result |
|---|---|
| MIDI notes 48 to 98 | Full range. The 12 holes on the panel cover 60 to 98 |
| Velocity 79 and up | Accented recordings |
| Mod wheel | More vibrato |
| Pitch bend | 2 semitones either way |
| Sustain pedal | Holds notes |
| Snap | MIDI and clicks land on the nearest note of the raga. The slide still adds a semitone on top |
| White keys | Middle C is Sa, each white key is the next note of the raga |
| Legato button | One note at a time, overlapping notes connect |

## Build

```
./build-mac.sh      # needs Xcode command line tools and python3
bash install.sh
```

| Path | Contents |
|---|---|
| `src/engine.h` | Sample playback, breath, hands, mic, echo, room |
| `src/plugin.cpp` | VST3 layer |
| `src/gui_mac.cpp`, `src/ui.html` | Panel, an HTML page in a native web view |
| `assets/` | Trimmed and looped samples, panel artwork |
| `tools/ragas.py` | The raga list. Edit it to add your own |
| `tools/prep.py` | Makes `samples.bin` and `src/zones.h` from the original recordings |
| `download/` | The built plugin, from the last tested build |
| `tests/` | Plays every key and checks pitch, noise and level; opens the panel in a Mac window and clicks through it |

GitHub Actions builds the plugin and runs these tests plus Steinberg's validator for each push, on Apple silicon (macOS 26) and Intel (macOS 15 and 26). Pushing a tag such as `v1.1.0` makes a release.

## Known limits

- Ragas use equal-tempered notes. Shruti and gamaka are up to you: use Scoop, pitch bend and vibrato.
- *Snap* uses every note of a raga in both directions. It does not enforce phrases or a different ascent and descent.
- macOS only, VST3 only.
- One recording per note and dynamic. Repeats vary slightly in pitch, level and start point.
- The blues harp borrows the chromatic's recordings below its own lowest note.

## Credits

Recordings are from the [Versilian Community Sample Library](https://github.com/sgossner/VCSL) (CC0). See [THIRD-PARTY.md](THIRD-PARTY.md). Not affiliated with Hohner, Ableton or Steinberg. VST is a trademark of Steinberg Media Technologies GmbH.
