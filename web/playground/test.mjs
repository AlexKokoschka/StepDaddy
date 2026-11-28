// Smoke test: the built firmware boots, StepBro plays its notes on a host
// clock, and the switch to Yummy makes sound.
import fs from 'fs';
const stub = { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0 };
const { instance } = await WebAssembly.instantiate(fs.readFileSync(new URL('site/stepmother.wasm', import.meta.url)), { wasi_snapshot_preview1: stub });
const e = instance.exports; e._initialize(); e.sim_init();
let energy = 0, notes = 0;
const tick = (n = 1) => { for (let i = 0; i < n; i++) { const p = e.sim_tick(); for (const x of new Int16Array(e.memory.buffer, p, 48)) energy += Math.abs(x); notes += e.sim_midi_count(); e.sim_midi_clear(); } };
const K = (r, c) => r * 5 + c, pad = (i) => K(1 + (i >> 2), i & 3);
const tap = (k) => { e.sim_key(k, 1); tick(30); e.sim_key(k, 0); tick(20); };
tick(50); tap(K(0, 1)); tap(pad(0)); tap(pad(8));
notes = 0; e.sim_system(0xFA); for (let i = 0; i < 96; i++) { e.sim_system(0xF8); tick(21); }
if (notes < 4) throw new Error('StepBro sent ' + notes + ' notes');
for (const k of [K(0, 2), K(2, 4), K(4, 4)]) { e.sim_key(k, 1); tick(10); }
for (const k of [K(0, 2), K(2, 4), K(4, 4)]) e.sim_key(k, 0); tick(150);
if (!e.sim_yummy()) throw new Error('Shift + Bank + Play did not switch to Yummy');
energy = 0; for (let i = 0; i < 96; i++) { e.sim_system(0xF8); tick(21); }
if (energy === 0) throw new Error('Yummy is silent');
console.log('PASS playground: StepBro notes', notes, 'Yummy audio', energy);
