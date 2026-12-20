# BARFWARE

![BARFWARE start-up screen](docs/manual/splash.png)

**BARFWARE is custom firmware that turns the M-VAVE Pocket AMP into a guitar loop station (a looper)**: a 15 second tape loop with count-in and whole-bar takes, a chain of effects, a bass amp, quantize, presets and ten screen visualizers.

It is a fork of [Pendel](https://github.com/hugelton/Pendel) by Leo Kuroshita (Hügelton Instruments). All the hard work of getting custom firmware onto this chip is theirs. BARFWARE changes what the looper and effects do.

**New here? Read the [manual](MANUAL.md).** It has pictures and explains every button.

![The home screen](docs/manual/home-annotated.png)

## What it does

```
IN → EFX1 → EFX2 → EFX3 → AMP → TAPE
```

- **Looper:** a **15 second** tape. VOL+ counts in, records, closes the take, overdubs and plays. VOL- stops; hold it to clear. Takes can be free or whole bars (1, 2, 4 or 8).
- **Tempo and click:** set the tempo and beats per bar, with a metronome click and accent. **AUTO TEMPO** (off by default) lets a take set its own tempo.
- **MIDI clock (new in 2.1):** follows the tempo of a drum machine or synth, and its play and stop start and stop the loop in time. Needs a USB host, such as a phone with a MIDI routing app (see the manual).
- **Quantize:** GRID (1/4, 1/8, 1/16), STRENGTH and SNAP pull your notes onto the beat after you record.
- **Effects (3 slots):** drive, fuzz, compressor, chorus / ensemble, auto-wah, bit crusher, phaser, tremolo, noise and gain. Chorus and phaser can **sync** to the tempo and have a **grit** control.
- **Amp:** a **BASS** model plus the original amp models, with input gain, gate and low cut.
- **Presets:** your settings are saved, and there are **5 preset slots**. Tap VOL+ and VOL- together to save, hold both for 3 seconds for the presets page, hold VOL- for 1 second on that page to delete a slot.
- **10 visualizers:** press the < and > keys together. The BARFWARE logo sits faintly behind each one.
- **Tuner and metronome**, a new start-up screen, and colour themes.

Loop audio is not saved; settings and presets are.

## Install

You need a Pocket AMP, a USB-C cable and a computer. Installing is **at your own risk**. You can always go back to the official firmware.

**Easiest: the web installer.** Open the [installer](https://barfwave.github.io/barfware/) in Chrome or Edge, plug the Pocket AMP in directly (no USB hub), and press Install.

**Or with a script:** download `barfware-2.1.0.fwsc` from the [Releases](../../releases) page, then run `python tools/pa_install.py barfware-2.1.0.fwsc` (see [BUILDING.md](BUILDING.md)). Keep the unit plugged in until it says done.

**Going back:** get the official firmware from M-VAVE and use the installer's *Return to the official firmware*, or flash the official file the same way. Presets are erased when you flash different firmware.

## Build it yourself

See [BUILDING.md](BUILDING.md). The hardware layer is [pendel-bsp](https://github.com/hugelton/pendel-bsp) (MPL-2.0).

## Status

Tested on one Pocket AMP, by one person. Please [open an issue](../../issues) with what you find, and tell us what the screen showed.

BARFWARE is developed with the help of an AI assistant (Claude, by Anthropic) for code, tests and documentation. The ideas, the sound and the decisions are the maintainer's.

## Licence and credits

[GPL-3.0-only](LICENSE), like Pendel. pendel-bsp is MPL-2.0; the bundled fonts and the JieLi SDK files keep their own licences ([LICENSING.md](LICENSING.md)). Thanks: [CREDITS.md](CREDITS.md).

M-VAVE and Pocket AMP are trademarks of their respective owners. BARFWARE is not affiliated with or endorsed by them.

Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments (Pendel). BARFWARE changes copyright (C) 2026 barfwave.
