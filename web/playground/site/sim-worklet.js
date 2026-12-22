// The Step Mother firmware running in an AudioWorklet: the real StepBro and
// Yummy Gummy code (compiled to WebAssembly), a host clock standing in for the
// music software, and a small drum kit for the MIDI notes StepBro sends.
const FS = 48000;

class Drums {
  constructor() { this.v = []; this.seed = 22222; }
  noise() { this.seed = (this.seed * 1103515245 + 12345) >>> 0; return (this.seed >>> 8) / 8388608 - 1; }
  // GM-style map from StepBro's sounds (pad 1 = MIDI 36).
  hit(note, vel) {
    const g = (vel / 127) ** 1.3;
    const i = (note - 36) & 15;
    const T = [
      { k: 'kick' }, { k: 'rim' }, { k: 'snare' }, { k: 'clap' },
      { k: 'snare', tone: 230 }, { k: 'tom', f: 90 }, { k: 'hat', d: 0.045 }, { k: 'tom', f: 110 },
      { k: 'hat', d: 0.03 }, { k: 'tom', f: 135 }, { k: 'hat', d: 0.32 }, { k: 'tom', f: 160 },
      { k: 'tom', f: 190 }, { k: 'cym', d: 1.2 }, { k: 'tom', f: 220 }, { k: 'cym', d: 0.7, ride: 1 },
    ][i];
    if (T.k === 'hat') this.v = this.v.filter(x => x.k !== 'hat');   // hats choke each other
    this.v.push(Object.assign({ t: 0, g, ph: 0, hp: 0, lp: 0, prev: 0 }, T));
    if (this.v.length > 24) this.v.shift();
  }
  sample() {
    let out = 0;
    const dt = 1 / FS;
    for (const x of this.v) {
      const t = x.t; let s = 0;
      switch (x.k) {
        case 'kick': {
          const f = 48 + 110 * Math.exp(-t * 28);
          x.ph += 2 * Math.PI * f * dt; s = Math.sin(x.ph) * Math.exp(-t * 7) * 1.1 + this.noise() * Math.exp(-t * 300) * 0.25;
          if (t > 0.6) x.done = 1; break;
        }
        case 'snare': {
          const f = x.tone || 185; x.ph += 2 * Math.PI * f * dt;
          const n = this.noise(); x.hp = 0.6 * (x.hp + n - x.prev); x.prev = n;
          s = Math.sin(x.ph) * Math.exp(-t * 22) * 0.5 + x.hp * Math.exp(-t * 14) * 0.7;
          if (t > 0.4) x.done = 1; break;
        }
        case 'clap': {
          const n = this.noise(); x.lp += 0.35 * (n - x.lp); const bp = n - x.lp;
          const env = (t < 0.03 ? Math.exp(-((t % 0.01) * 400)) : Math.exp(-(t - 0.03) * 18));
          s = bp * env * 0.8; if (t > 0.5) x.done = 1; break;
        }
        case 'rim': {
          x.ph += 2 * Math.PI * 1700 * dt; s = Math.sin(x.ph) * Math.exp(-t * 90) * 0.6 + this.noise() * Math.exp(-t * 200) * 0.2;
          if (t > 0.1) x.done = 1; break;
        }
        case 'tom': {
          const f = x.f * (1 + 0.5 * Math.exp(-t * 18)); x.ph += 2 * Math.PI * f * dt;
          s = Math.sin(x.ph) * Math.exp(-t * 9) * 0.8; if (t > 0.7) x.done = 1; break;
        }
        case 'hat': {
          const n = this.noise(); const h = n - x.prev; x.prev = n; x.hp = 0.5 * (x.hp + h);
          s = x.hp * Math.exp(-t / x.d) * 0.45; if (t > x.d * 6) x.done = 1; break;
        }
        case 'cym': {
          const n = this.noise(); const h = n - x.prev; x.prev = n;
          x.ph += 2 * Math.PI * 3200 * dt;
          s = (h * 0.5 + (x.ride ? Math.sin(x.ph) * 0.15 : 0)) * Math.exp(-t / (x.d * 0.4)) * 0.35;
          if (t > x.d * 3) x.done = 1; break;
        }
      }
      out += s * x.g; x.t += dt;
    }
    if (this.v.some(x => x.done)) this.v = this.v.filter(x => !x.done);
    return out;
  }
}

class StepMotherProcessor extends AudioWorkletProcessor {
  constructor() {
    super();
    this.ready = false;
    this.buf = new Float32Array(48); this.pos = 48;
    this.drums = new Drums();
    this.playing = false; this.bpm = 120; this.clockAcc = 0;
    this.lastLeds = ''; this.ledTimer = 0;
    this.port.onmessage = (e) => this.onMessage(e.data);
  }
  onMessage(m) {
    if (m.type === 'module') {
      const stub = { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0 };
      const imports = { wasi_snapshot_preview1: stub };
      try { this.inst = new WebAssembly.Instance(m.module, imports); }
      catch (err) { this.inst = new WebAssembly.Instance(new WebAssembly.Module(m.bytes), imports); }
      this.x = this.inst.exports;
      if (this.x._initialize) this.x._initialize();
      this.x.sim_init();
      for (let i = 0; i < 50; i++) this.x.sim_tick();
      this.demo();
      this.ready = true;
      this.port.postMessage({ type: 'ready' });
    } else if (!this.ready) {
      return;
    } else if (m.type === 'key') {
      this.x.sim_key(m.key, m.down ? 1 : 0);
    } else if (m.type === 'knob') {
      this.x.sim_knob(m.value);
    } else if (m.type === 'transport') {
      if (m.play && !this.playing) { this.x.sim_system(0xFA); this.clockAcc = 0; this.playing = true; this.x.sim_system(0xF8); }
      else if (!m.play && this.playing) { this.x.sim_system(0xFC); this.playing = false; }
    } else if (m.type === 'mode') {
      // As on the device after a replug: a running host restarts both engines.
      if (this.playing) this.x.sim_system(0xFC);
      this.x.sim_mode(m.mode);
      for (let i = 0; i < 30; i++) this.x.sim_tick();
      if (this.playing) { this.x.sim_system(0xFA); this.clockAcc = 0; this.x.sim_system(0xF8); }
      this.lastLeds = '';
    } else if (m.type === 'bpm') {
      this.bpm = m.bpm;
    }
  }
  // A starter beat for StepBro, entered with the panel like a person would:
  // kick on 1 5 9 13, snare on 5 13, closed hat on the off-beats.
  demo() {
    const x = this.x, K = (r, c) => r * 5 + c, pad = (i) => K(1 + (i >> 2), i & 3);
    const tap = (k) => { x.sim_key(k, 1); for (let i = 0; i < 40; i++) x.sim_tick(); x.sim_key(k, 0); for (let i = 0; i < 40; i++) x.sim_tick(); };
    const wait = (ms) => { for (let i = 0; i < ms; i++) x.sim_tick(); };
    const sound = (p, steps) => { tap(K(0, 0)); tap(pad(p)); tap(K(0, 1)); for (const s of steps) tap(pad(s)); wait(600); };
    sound(0, [0, 4, 8, 12]);
    sound(2, [4, 12]);
    sound(6, [2, 6, 10, 14]);
    tap(K(0, 0)); tap(pad(0));     // back to Note mode with the kick selected
    for (let i = 0; i < 600; i++) x.sim_tick();
    x.sim_midi_clear();
  }
  step() {
    const x = this.x;
    if (this.playing) {
      this.clockAcc += 1;
      const per = 60000 / (this.bpm * 24);
      while (this.clockAcc >= per) { this.clockAcc -= per; x.sim_system(0xF8); }
    }
    const p = x.sim_tick();
    const pcm = new Int16Array(x.memory.buffer, p, 48);
    const n = x.sim_midi_count();
    if (n) {
      const q = new Uint8Array(x.memory.buffer, x.sim_midi(), n * 3);
      for (let i = 0; i < n; i++) {
        const st = q[i * 3] & 0xf0;
        if (st === 0x90 && q[i * 3 + 2] > 0) this.drums.hit(q[i * 3 + 1], q[i * 3 + 2]);
      }
      x.sim_midi_clear();
    }
    for (let i = 0; i < 48; i++) this.buf[i] = pcm[i] / 32768 * 0.9 + this.drums.sample() * 0.55;
    this.pos = 0;
    if (++this.ledTimer >= 16) {
      this.ledTimer = 0;
      const leds = Array.from(new Uint8Array(x.memory.buffer, x.sim_leds(), 20));
      const info = [x.sim_yummy(), x.sim_yummy_page(), x.sim_bro_note(), x.sim_bro_sound(), x.sim_recording(), x.sim_chain(), x.sim_fn_sel(), x.sim_get_mode()];
      const state = leds.join(',') + '|' + info.join(',');
      if (state !== this.lastLeds) {
        this.lastLeds = state;
        this.port.postMessage({ type: 'state', leds, yummy: info[0], page: info[1], broNote: info[2], broSound: info[3], rec: info[4], chain: info[5], fn: info[6], mode: info[7] });
      }
    }
  }
  process(inputs, outputs) {
    const out = outputs[0];
    if (!this.ready) return true;
    const L = out[0], R = out[1] || out[0];
    for (let i = 0; i < L.length; i++) {
      if (this.pos >= 48) this.step();
      const s = Math.max(-1, Math.min(1, this.buf[this.pos++]));
      L[i] = s; R[i] = s;
    }
    return true;
  }
}
registerProcessor('stepmother', StepMotherProcessor);
