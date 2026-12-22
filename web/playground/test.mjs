// Smoke test: the built firmware boots, StepBro plays its notes on a host
// clock, the switch to Yummy makes sound, and the three instrument modes
// keep the right engine.
import fs from 'fs';
const stub = { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0 };
const { instance } = await WebAssembly.instantiate(fs.readFileSync(new URL('site/stepmother.wasm', import.meta.url)), { wasi_snapshot_preview1: stub });
const e = instance.exports; e._initialize(); e.sim_init();
let energy = 0, notes = 0;
const tick = (n = 1) => { for (let i = 0; i < n; i++) { const p = e.sim_tick(); for (const x of new Int16Array(e.memory.buffer, p, 48)) energy += Math.abs(x); { const n = e.sim_midi_count(), q = new Uint8Array(e.memory.buffer, e.sim_midi(), n * 3); for (let j = 0; j < n; j++) if ((q[j * 3] & 0xF0) === 0x90 && q[j * 3 + 2]) notes++; } e.sim_midi_clear(); } };
const K = (r, c) => r * 5 + c, pad = (i) => K(1 + (i >> 2), i & 3);
const tap = (k) => { e.sim_key(k, 1); tick(30); e.sim_key(k, 0); tick(20); };
tick(50); tap(K(0, 1)); tap(pad(0)); tap(pad(8));
notes = 0; e.sim_system(0xFA); for (let i = 0; i < 96; i++) { e.sim_system(0xF8); tick(21); }
if (notes < 2) throw new Error('StepBro sent ' + notes + ' notes');
for (const k of [K(0, 2), K(2, 4), K(4, 4)]) { e.sim_key(k, 1); tick(10); }
for (const k of [K(0, 2), K(2, 4), K(4, 4)]) e.sim_key(k, 0); tick(150);
if (!e.sim_yummy()) throw new Error('Shift + Bank + Play did not switch to Yummy');
energy = 0; for (let i = 0; i < 96; i++) { e.sim_system(0xF8); tick(21); }
if (energy === 0) throw new Error('Yummy is silent');
// Instrument modes (1.5.0): StepBro only silences Yummy; Yummy only stops StepBro's notes.
const run = () => { e.sim_system(0xFC); tick(30); e.sim_system(0xFA); energy = 0; notes = 0; for (let i = 0; i < 96; i++) { e.sim_system(0xF8); tick(21); } };
e.sim_mode(1); tick(30); run();
if (e.sim_get_mode() !== 1 || e.sim_yummy() || energy !== 0 || notes < 2) throw new Error('StepBro only: yummy ' + e.sim_yummy() + ' audio ' + energy + ' notes ' + notes);
e.sim_mode(2); tick(30); run();
if (!e.sim_yummy() || energy === 0 || notes !== 0) throw new Error('Yummy only: audio ' + energy + ' notes ' + notes);
e.sim_mode(0); tick(30); run();
if (energy === 0 || notes < 2) throw new Error('Both: audio ' + energy + ' notes ' + notes);
console.log('PASS playground: StepBro notes', notes, 'Yummy audio', energy, '; StepBro-only, Yummy-only and both modes');
