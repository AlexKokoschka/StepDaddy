// Browser build of the Step Mother firmware: StepBro and Yummy Gummy, the
// same sources as the board, with the hardware replaced by a few hooks the
// web page drives (keys, knob, LEDs, MIDI out, a host clock and audio out).
// Based on the host harness in tests/integration.c.
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "merged.h"
#include "persist.h"
#include "telemetry.h"
#include "ui.h"
#include "panel.h"
#include "audio.h"
#include "storage.h"
#include "seq303.h"
#include "voice303.h"

#define EXPORT(name) __attribute__((export_name(#name)))

uint64_t test_now_us = 1000000;
static uint32_t raw_keys, pr, rel;
static uint16_t knob = 2048;
static uint8_t led[N_LEDS];
static voice_t v;
static int16_t out[48];

// MIDI notes StepBro sends (and Yummy's MIDI out): the page plays drums.
#define MIDI_Q 256
static uint8_t midi_q[MIDI_Q][3];
static int midi_n;

uint32_t panel_keys(void) {return raw_keys;}
uint32_t panel_pressed(void) {uint32_t x=pr;pr=0;return x;}
uint32_t panel_released(void) {uint32_t x=rel;rel=0;return x;}
uint16_t panel_knob(void) {return knob;}
void leds_set(int i,uint8_t n) {if(i>=0&&i<N_LEDS)led[i]=n;}
void leds_task(void) {}
void midi_send(uint8_t status,uint8_t d1,uint8_t d2) {
  if(midi_n<MIDI_Q){midi_q[midi_n][0]=status;midi_q[midi_n][1]=d1;midi_q[midi_n][2]=d2;midi_n++;}
}
void audio_note_on(int n,bool a,bool l) {seq_voice_muted=true;voice_note_on(&v,n,a,l);}
void audio_chord_on(const uint8_t *n,int count,bool a,voice_mode_t m) {seq_voice_muted=true;voice_chord_on(&v,n,count,a,m);}
void audio_note_off(void) {seq_voice_muted=false;voice_note_off(&v);}
static bool muted;
void audio_mute(bool on) {muted=on;}
void audio_set_params(const voice_params_t *p) {voice_set_params(&v,p);}
void audio_seq(bool run) {if(run)seq_start(&v);else seq_stop(&v);}
void audio_seq_ext_start(void) {seq_start_ext(&v);}
void audio_ext_step(uint32_t n) {seq_ext_step(&v,n);}
void audio_metronome(bool on) {(void)on;}
bool audio_midi_out_pop(uint8_t *n,uint8_t *vel) {(void)n;(void)vel;return false;}
uint32_t audio_underruns(void){return 0;}
uint32_t audio_event_dropped(void){return 0;}
uint32_t audio_midi_dropped(void){return 0;}
uint32_t merged_usb_late_packets(void){return 0;}
uint32_t merged_midi_dropped(void){return 0;}
uint16_t audio_cpu_peak_max(void){return 0;}
uint8_t audio_cpu_avg(void) {return 0;}
uint8_t audio_cpu_peak(void) {return 0;}
void audio_profile_reset(void){}
bool audio_profile_reset_pending(void){return false;}
bool audio_profile_get(audio_profile_t *p){memset(p,0,sizeof(*p));return false;}

EXPORT(sim_init) void sim_init(void) {
  voice_init(&v);seq_init();ui_init();merged_init();persist_init();
}
// Keys 0..24 (row*5+col); see panel.h.
EXPORT(sim_key) void sim_key(int k,int down) {
  uint32_t bit=1u<<k;
  if(down){if(!(raw_keys&bit)){raw_keys|=bit;pr|=bit;}}
  else if(raw_keys&bit){raw_keys&=~bit;rel|=bit;}
}
EXPORT(sim_knob) void sim_knob(int x) {knob=(uint16_t)(x<0?0:x>4095?4095:x);}
// Host transport: 0xFA start, 0xF8 clock (24 per beat), 0xFC stop.
EXPORT(sim_system) void sim_system(int status) {merged_midi_system((uint8_t)status,0,0);}
// Instrument mode (1.5.0): 0 both, 1 StepBro only, 2 Yummy only. The device
// takes it from the pad held at power-up; the page switches it directly.
EXPORT(sim_mode) void sim_mode(int m) {merged_set_mode((uint8_t)m);}
EXPORT(sim_get_mode) int sim_get_mode(void) {return merged_mode();}
// One millisecond: the firmware's 1 ms tasks, then 48 samples of Yummy (48 kHz).
EXPORT(sim_tick) int16_t *sim_tick(void) {
  test_now_us+=1000;merged_task_fast();merged_task_1ms();
  seq_tick(&v,48);voice_render(&v,out,48);
  if(muted)memset(out,0,sizeof(out));
  return out;
}
EXPORT(sim_leds) uint8_t *sim_leds(void) {return led;}
EXPORT(sim_midi_count) int sim_midi_count(void) {return midi_n;}
EXPORT(sim_midi) uint8_t *sim_midi(void) {return &midi_q[0][0];}
EXPORT(sim_midi_clear) void sim_midi_clear(void) {midi_n=0;}
// Which engine the panel shows: 1 = Yummy, 0 = StepBro.
extern int test_yummy_active(void);
EXPORT(sim_yummy) int sim_yummy(void) {return test_yummy_active();}
extern int test_yummy_page(void);
EXPORT(sim_yummy_page) int sim_yummy_page(void) {return test_yummy_page();}
extern int test_bro_grid_note(void), test_bro_selected_pad(void), test_bro_recording(void), test_yummy_recording(void);
// StepBro: 1 = Note mode, 0 = Pattern mode; the selected sound (pad 0..15).
EXPORT(sim_bro_note) int sim_bro_note(void) {return test_bro_grid_note();}
EXPORT(sim_bro_sound) int sim_bro_sound(void) {return test_bro_selected_pad();}
EXPORT(sim_recording) int sim_recording(void) {return test_yummy_active()?test_yummy_recording():test_bro_recording();}
extern int test_bro_chain_editing(void), test_yummy_chain_entry(void), test_yummy_fn_sel(void);
// Chain entry in progress on the engine shown; Yummy's selected Function pad.
EXPORT(sim_chain) int sim_chain(void) {return test_yummy_active()?test_yummy_chain_entry():test_bro_chain_editing();}
EXPORT(sim_fn_sel) int sim_fn_sel(void) {return test_yummy_fn_sel();}
