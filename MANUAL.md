# BARF WARE Manual

How to use BARF WARE on the M-VAVE Pocket AMP. No experience needed. If you can plug in a bass and press a button, you can do all of this.

BARF WARE is a fork of [Pendel](https://github.com/hugelton/Pendel). This manual covers what the looper does with this firmware loaded. For installing it, see the [README](README.md) and `BUILDING.md`.

---

## 1. What this is

A pocket guitar loop station (a looper) with an effects chain, a tape looper, a tuner and a screen that moves with your playing.

It was built for one job: **record a long loop of a bass riff and play over it** (for example, bass loops under a synth setup). The loop is 15 seconds long. Everything else is there to make that sound good.

You get:

- **3 effect slots** (EFX1, EFX2, EFX3) and an **amp** with a bass model
- **A tape looper**: 15 seconds, count-in, whole-bar takes, quantize
- **A metronome click** and a tempo
- **A tuner**
- **10 visualizers** (screen animations)
- **Save and 5 presets**, so it starts how you like it

---

## 2. The buttons

Learn these first. The whole manual uses these names.

![The controls](docs/manual/controls.png)

| Name | What it is |
|---|---|
| **PARA knob** (the big dial) | Turn it to change the highlighted value. On screen its chip says **KNOB**. |
| **PARA knob push** (SEL) | Push it to open the highlighted thing. |
| **MASTER knob** | The overall volume. |
| **< and > keys** | The two arrow keys that move the highlight: previous / next card or row. On screen their chip says **L/R**. |
| **HOME** | Tap: go back to the home screen. Hold: open the MENU. |
| **VOL+** | The tape button. Records, closes the take, overdubs, plays. |
| **VOL-** | Stops the tape. |

In this manual, "the knob" means the **PARA knob**.

Look at the bottom of the screen. The little hint chips tell you what each button does on the page you are on.

---

## 3. The home screen

The home screen has three rows.

![The home screen, labelled](docs/manual/home-annotated.png)

The header shows the current tempo (like `130`) and the volume.

- **Move around:** use the < and > keys. The highlighted card has a bright outline.
- **Change a value:** turn the knob. On a card it changes the main value of that card (the effect's first control, the amp's gain, the tape level).
- **Open a card:** push the knob. That opens that card's full page.
- **Go back:** tap HOME.

### What it starts with

Every time the looper starts it comes up ready to play:

- EFX1: **FUZZ** (a little)
- EFX2 and EFX3: off
- AMP: clean, on the BASS model
- 130 BPM, 4 beats per bar, 8-bar takes, click at a low volume

You can save your own start-up setting (section 8). The power-on picture shows for 5 seconds, then the home screen appears:

<img src="docs/manual/splash.png" width="240" alt="splash">

---

## 4. Effects (EFX1, EFX2, EFX3)

![Select a card, push the knob](docs/manual/effects.png)

Select a card, push the knob. The page has rows. Move between rows with the < and > keys and change values with the PARA knob.

- **TYPE** is the first row. Turn the knob to pick the effect. **OFF** switches the slot off.
- **MIX** is how much of the effect you hear.
- The rows below are that effect's own controls.

The effects:

| Effect | What it does |
|---|---|
| **DRIVE** | Warm overdrive. |
| **FUZZ** | Thick fuzz. |
| **COMP** | Compressor: evens out your playing. SQUASH is how hard, LEVEL is the output. |
| **CHORUS** | Thickens the sound. MODE is CHORUS or ENSEMBLE (three voices). RATE, DEPTH and GRIT too. |
| **WAH** | Wah. |
| **CRUSH** | Bit-crusher. Lo-fi and crunchy. |
| **PHASER** | Swirly sweep. Also has SYNC and GRIT. |
| **TREMOLO** | Volume wobble. |
| **NOISE** | Noise. |
| **GAIN** | Plain volume boost. |

Two special rows on CHORUS and PHASER:

- **SYNC** locks the movement to the tempo. OFF = free running. Otherwise: 1 BAR, 2 BEATS, 1 BEAT or 1/2 BEAT.
- **GRIT** makes the effect dirty. Low = clean and smooth. High = saturated and crunchy.

Notes:

- The effect list is short on purpose. Memory is full of loop. Some effects from Pendel (delay, reverb, pitch) don't fit with a 15-second loop, so they are skipped.

---

## 5. The amp

Push the knob on the **AMP** card.

- **MODEL** chooses the amp sound. **BASS** is the one tuned for bass: warm, a bit of mid push, and a cabinet that works from about 40 Hz to 5 kHz.
- Gain, bass, mid, treble, level, and cabinet on/off are in the rows.

If it sounds too clean or too dirty: use the amp's **GAIN**, or put FUZZ or DRIVE in EFX1.

---

## 6. The looper (the tape)

The tape records what you play and loops it. You can build a loop in layers (overdub).

### The basics

All of this uses **VOL+** (the tape button) and **VOL-** (stop).

1. **Start.** With an empty tape, press **VOL+**. You get a **count-in**: one bar of clicks (even if the click is off). Then it records.
2. **Play your riff.** The take is a whole number of bars (see TAKE below). It closes by itself on a bar line, or press **VOL+** to close it.
3. **It plays back.** Press **VOL+** again to **overdub** (add a layer). Press it again to go back to just playing.
4. **Stop.** Press **VOL-**. Press **VOL-** again (when stopped) to play from the top.
5. **Clear.** Hold **VOL-** for 2 seconds. The tape is empty again.

![The tape: what each VOL+ press does](docs/manual/tape-flow.png)

The tape row on the home screen shows the loop, with the beat and bar lines and a red playhead. Its label tells you the state:

![REC, PLAY and STOP on the tape row](docs/manual/tape-states.png)

You can also use the **knob push** on the TAPE row (it works like VOL+; holding it 0.7 s stops, holding 2 s clears).

### The tape level

Select the **TAPE** row and turn the knob. That is how loud the loop is compared to your live playing.

### The loop is 15 seconds

That is the most BARF WARE will do. If your loop is longer than 15 seconds at the tempo you set, shorten the take or raise the tempo. This is the reason many effects were removed: the loop gets all the memory.

---

## 7. The REC box and the RECORD page

The **REC box** on the home screen shows how a take will go: for example **8 BARS** and `4 BEATS  1/8`.

- Turn the knob on the REC box to change the take length.
- Push the knob to open the **RECORD page**.

![The REC box, the RECORD page and its lower rows](docs/manual/record.png)

### The RECORD page rows

| Row | What it does |
|---|---|
| **TAKE** | How long a take is: FREE, 1, 2, 4 or 8 bars. A take always closes on a bar line, so loops stay in time. |
| **TEMPO** | The tempo in BPM. Once a loop exists it shows the loop's tempo. |
| **BEATS** | Beats per bar (1 to 8). |
| **CLICK** | Metronome on or off. Push the knob to flip it. |
| **ACCENT** | Accent the first beat of the bar. |
| **LEVEL** | Click volume. |
| **GRID** | Quantize grid: 1/4, 1/8 or 1/16. |
| **STRENGTH** | How hard quantize pulls notes onto the grid (0 to 100 %). |
| **SNAP** | Push the knob to apply quantize to the loop. |
| **AUTO TEMPO** | **OFF** (the default): the tempo stays what you set, even if a take comes out a little long or short. **ON**: a take that doesn't fit your tempo sets its own, and the tempo changes to match it. Push the knob to flip it. |
| **CLOCK** | **OFF** (the default): the loop station ignores any MIDI clock. **FOLLOW**: it follows an outside MIDI clock. It shows WAIT until a clock arrives, then the tempo it hears. See "MIDI clock" below. |

### Tempo lock

With AUTO TEMPO off (the default), your tempo never changes when you record; a take is fitted to the nearest whole number of beats. With it on, a take that doesn't fit your tempo changes the tempo to match it. A take that is a whole number of beats at your tempo keeps that tempo either way. If you set 150 BPM and record 4 bars, the loop is 150 BPM. It does not get folded to 75.

### MIDI clock

![The CLOCK row: OFF, WAIT, then the tempo it hears](docs/manual/clock.png)

BARFWARE can follow the tempo and the play / stop buttons of a drum machine or synth, so your loop stays in time with it. The unit is a USB device: it can follow a clock, but it can't send one.

**Connect it.** The unit's USB port must be plugged into something that sends MIDI to it (a computer, a phone with a MIDI routing app, or a USB MIDI host box). Two USB devices can't talk to each other directly. It has been tested with an iPhone, a powered USB hub and the Midiflow app, routing the clock from an M-VAVE FM-1 into the unit.

**Use it.**

1. Turn on MIDI clock output on your drum machine or synth.
2. On the RECORD page, set **CLOCK** to FOLLOW. It shows WAIT.
3. Start your drum machine. The row shows the tempo it hears (for example 120 BPM) and the tempo follows it, in whole BPM.
4. Record your loop while it runs. The loop is made at that tempo.
5. Now **play** on the drum machine plays your loop from its first beat, and **stop** stops it. If the loop drifts more than about 10 ms from the beat, it is pulled back on the next time round.

**Good to know.** The tempo follows the clock only while the tape is empty. A loop that is recorded keeps its own tempo. If the unit shows double or half the tempo you expect, change the tempo factor on the route in your routing app. CLOCK is off every time you turn the unit on, and it is not saved in presets.

### Quantize (tidying up your timing)

Quantize nudges your hits toward the grid. How to use it:

1. Record a loop.
2. Open the RECORD page. Choose a **GRID** (1/8 is a good start) and a **STRENGTH** (try 50 %).
3. Push **SNAP**. The row says **DONE** when it is finished.

It works by dropping or repeating tiny blocks of audio, so it is crude: long sustained notes can buzz a little. There is no undo. If you don't like it, clear the tape and record again, or lower the strength.

---

## 8. Saving your setup and presets

### Save

Tap **VOL+ and VOL- together** (a quick tap, both at once). A banner says **SAVED** and the slot number, like `SAVED 1`.

It saves the **settings**: the effects, amp, tape level, tempo, take length, quantize and the click. It does **not** save the loop audio.

### What comes back when you turn it on

The looper starts with the preset you saved most recently.

### The 5 preset slots

Hold **VOL+ and VOL- together for 3 seconds**. The **PRESETS** page opens. (You can also get there from the MENU: **PRESETS**.)

![Presets: how to save, open, load and delete](docs/manual/presets-flow.png)

There are five slots. Each shows **SAVED** or **EMPTY**.

| To do this | Do this |
|---|---|
| Pick a slot | < and > keys or the PARA knob |
| **Load** it | Push the knob |
| **Save** into it (new or replace) | Tap VOL+ and VOL- together |
| **Delete** it | Hold **VOL-** for 1 second |

When you save, load or delete, a message pops up for a moment:

![The messages](docs/manual/banners.png)

Each slot is separate. Saving or deleting one never touches the others.

**Example:** set up a fuzzy bass sound. Open PRESETS, pick slot 1, tap VOL+ and VOL-. Then make a clean chorus sound, pick slot 2, and save again. Turn the looper off and on. Slot 1 and slot 2 are both still there.

A firmware update wipes the presets. Write down settings you care about.

---

## 9. The MENU

![MENU, tuner and presets](docs/manual/menu-tuner-presets.png)

Hold **HOME** to open the MENU. Tap HOME to close it. Move with the < and > keys, change with the PARA knob, and push the knob where it says OPEN.

| Row | What it does |
|---|---|
| **INPUT GAIN** | How hot the input is. |
| **GATE** | Noise gate for the input. |
| **LOW CUT** | Cuts rumble below a frequency. |
| **COLOR** | The screen colours. Turn the knob to try them (AMBER is the default). |
| **MASTER** | Overall volume. |
| **TAPE LEVEL** | Loop volume. |
| **TEMPO** | The tempo in BPM. |
| **METRONOME** | Click on/off. Push to open the RECORD page. |
| **TUNER** | Push to open the tuner. |
| **PRESETS** | Push to open the preset slots. |
| **VERSION** | The firmware version. |
| **CPU** | How busy the chip is. |

---

## 10. The tuner

Push the knob on the **IN box** (the input) on the home screen, or use MENU then TUNER.

Play a string. The screen shows the note (like **D3**), how many **cents** sharp or flat you are, and the frequency. Aim the marker at the middle. The footer says MUTED when the output is silenced while you tune. Push the knob to close it.

---

## 11. Visualizers

Press **both arrow keys (< and >) together** to open a visualizer. They move with the tempo and your playing.

- **Switch:** use the < and > keys to go through the 10 of them. A number like `3/10` shows for a moment.
- **Close:** push the PARA knob, or press < and > together again.

| # | Name | What it looks like |
|---|---|---|
| 1 | Waveform | Your sound as a line. |
| 2 | Scrolling | A level history scrolling past. |
| 3 | Pulse rings | Rings that pop on each beat. |
| 4 | Beat disk | A disk that throbs on the beat. |
| 5 | Radial bars | Bars in a circle. |
| 6 | Shapes | Shapes (3 to 6 sides) over the dimmed startup picture. |
| 7 | LED bars | An old-school LED meter. |
| 8 | Mirror bars | Mirrored bars. |
| 9 | Lissajous | A swirling curve. |
| 10 | Grid pulse | A grid that pulses. |

It opens on number 3 (Pulse rings). The BARFWARE logo sits faintly behind every one.

![The 10 visualizers](docs/manual/visualizers.png)

---

## 12. Tips and ideas

- **Bass riff over a synth:** set TAKE to 4 or 8 bars, press VOL+, play the riff through the count-in, then solo on top.
- **A tight loop:** use a click, set the tempo first, and quantize at 50 % with a 1/8 grid.
- **Thick bass:** EFX1 = FUZZ, EFX2 = CHORUS (GRIT low), AMP model = BASS.
- **Make it move to the music:** use SYNC on CHORUS or PHASER at 1 BAR or 2 BEATS.
- **Lost?** Tap HOME. That always takes you to the home screen.

---

## 13. Troubleshooting

**It won't start.** Re-flash the official M-VAVE firmware (see the [README](README.md), "Going back"). It drops into its boot loader after crashed starts, so it can always be reflashed.

**A value won't change.** Make sure the right card or row is highlighted (bright outline). Then turn the knob.

**I pressed save and got SAVE FAILED.** Try again. If it keeps failing, re-flash the firmware. Please tell us what the banner said.

**The loop is too short/too long.** The loop is exactly 15 seconds at most. A take closes on a bar line, so it can be shorter. Change TAKE, BEATS or TEMPO.

**An effect is missing from the TYPE list.** It doesn't fit with the 15-second loop. See section 4.

**The screen glitches when a visualizer is open.** Close it and tell us. The screen drawing shares time with the sound.

**Weird sound after SNAP.** Quantize is crude and has no undo. Clear the tape and record again, with a lower STRENGTH.

---

## 14. Known limits

- It has been tested on one Pocket AMP, by one person. Please report what you find.
- The loop is 15 seconds. That is a deliberate choice.
- MIDI clock follow needs a USB host (a computer, a phone with a routing app, or a host box). It only follows: it can't send a clock. It has been tested with one drum machine, one phone and one routing app.
- Presets keep settings, not loop audio.
- A firmware update erases presets.

---

## 15. Quick card

![The controls](docs/manual/controls.png)

```
VOL+            tape: record, close, overdub, play
VOL-            tape: stop (tap again to play)  |  hold 2 s: clear
HOME            tap: home screen  |  hold: MENU
< and > keys    move around
PARA knob       change the value
PARA push       open
MASTER knob     volume
VOL+ & VOL- tap       save into the chosen slot
VOL+ & VOL- hold 3 s  presets page
VOL- hold 1 s on PRESETS  delete the slot
< and > together     visualizer on/off
RECORD > CLOCK     FOLLOW: follows MIDI clock; play / stop on your drum machine starts / stops the loop
```

Have fun. Make something loud and a bit broken.
