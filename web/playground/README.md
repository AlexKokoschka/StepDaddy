# Web playground

The page at [stepmother-sequencer.com/try](https://stepmother-sequencer.com/try/):
the Step Mother and Step Sister in the browser, running the real StepBro and
Yummy Gummy firmware with sound, LEDs and a guide to every key.

- `src/sim.c` replaces the hardware: keys, knob, LEDs, MIDI out, the host
  clock and the audio output become functions the page calls. Everything else
  is `firmware/StepMother2`, built from the same sources as the board (the host
  test harness in `tests/` supplies the flash and engine hooks).
- `site/` is the page: `index.html` (panel, hints, guide), `sim-worklet.js`
  (runs the firmware in an AudioWorklet, with a 120 BPM host clock and a small
  synthesized drum kit for StepBro's MIDI notes) and the two panel photos.
- `build.sh` compiles `site/stepmother.wasm` with clang's `wasm32-wasi`
  target; `test.mjs` is a Node smoke test. CI builds and tests it on every
  push and publishes the finished `site/` to the `builds` branch under
  `playground/`.
- `src/prepare_photos.py` straightens the front photos, removes dust specks,
  cuts the devices onto white and maps the keys, knob and LEDs.

To update the live page after a firmware release, copy the `playground/`
files from the `builds` branch into the website's `try/` folder.

Licence: GPL-3.0-or-later, like the firmware it runs.
