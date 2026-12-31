# ST@R•FL€X for the M-VAVE FM-1

![The start-up screen](docs/img/s.png) ![First Flight](docs/img/first-flight.png) ![F.I.L.E.X.](docs/img/filex.png) ![Monstro](docs/img/monstro.png)

**[Play it in your browser](https://markstez05.github.io/starflex-fm1/play/)**

A synth firmware built around the album [ST@R•FL€X](https://open.spotify.com/artist/6zrffBZmOWviVgVeyoek44) by Mark Stesney.

- 112 sounds in eight banks, 14 for each track, including a choir and a solo opera voice
- Six voices, seven kinds of oscillator, filter, LFO, drive, chorus, echo, reverb, arp and a note looper
- UMMPH on any sound: thicker, louder in feel, with a low end that holds while the top gets dirty, and a WIDE knob beside it
- A drum kit: one drum a key, with FAT, LONG, EDGE and XCITE on the four knobs
- A loop with four layers, each with its own sound and level, on a page of its own. Quantize can be changed afterwards
- A demo of every song on that page, taken apart into its layers, and room to keep eight loops of your own
- Press PLAY for a loop from the track you're on, and play over it
- Song key: every key you press lands in the key of the track you're on
- Learn the riff: the next key lights up, and the song waits until you hit it
- Press harder on a held key to open the filter, add vibrato, or both
- A different song starts it up each time
- Every track has its own scene, and your notes drive it
- The effects run on the second core. If a unit can't run it, everything falls back to one

## Install

Download `Install-STARFLEX.html` from the [latest release](https://github.com/markstez05/starflex-fm1/releases/latest) and open it in Chrome or Edge, with the FM-1 connected by its back USB port. Back up your own sounds first.

If the FM-1 waits at UPDATING 0%, unplug the USB cable, try another port on the computer, and press Install again. The same page puts M-VAVE's own firmware back.

## Controls

| Control | Job |
|---|---|
| MASTER | Level |
| SELECT | Tempo. On the loop page, scroll through the demos, your loops and a new one |
| PRESETS | Sound. It runs through every track's voices and leaves the song playing |
| ALGORITHM | Arp pattern. On the loop page, quantize |
| KNOB 1–4 | Filter, LFO, Echo, Xcite |
| SEL | Next track, and its song. After RmR comes the drum kit |
| PLAY / REC | Loop. REC while it plays adds a layer, up to four. REC twice without playing takes the newest layer off |
| HOME | Back to the first page. From there, to the loop page |
| SEQ | Hold |
| SAVE | Keep a sound in one of eight logs. On the loop page, keep the loop |
| EDIT, on the loop page | Change the voice of the layer you touched last. PRESETS goes through them |
| FX, ENV, LFO, EDIT, GLO | Four new jobs for the four knobs. GLO again opens JAM, and once more the ship's settings |
| FX twice: KNOB 1–4 | FULL POWNER: ummph, how wide it reaches, sub, and bite |
| JAM: KNOB 1–4 | Song key (all of it, or five notes), Learn the riff, what pressing harder does, how light a touch it takes |

There are a few things we're not telling you about.

## Build

Clone [fm1-base](https://github.com/charlesvestal/fm1-base) with its submodule, set up its toolchain (`tools/setup_toolchain.sh --only jieli,ac79-sdk`), then run `tools/build.py PATH_TO_THIS_REPO --release X.Y`. Add `--host` for the simulator; `tests/` holds its scenarios.

## Licence and credits

The code is under the [Mozilla Public License 2.0](LICENSE). It is built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita.

The ST@R•FL€X name, the logo (`logo.h`, `docs/img/`) and the songs are not covered by that licence. All rights reserved.

The lettering on screen comes from Archivo Black and JetBrains Mono (SIL Open Font License 1.1).

The code was written with Claude, Anthropic's AI model.

Not affiliated with M-VAVE. FM-1 is their trademark.
