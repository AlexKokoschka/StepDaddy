#include "merged.h"
#include "persist.h"
#include "panel.h"
#include "ui.h"
#include "audio.h"
#include "pico/stdlib.h"
#include <stdlib.h>

static bool yummy_visible,wait_release;
static uint32_t physical,visible_keys,y_pressed,y_released;
static uint32_t prefix_since;
static bool prefix_wait;
static uint8_t mode;              // MERGED_MODE_*
static uint32_t banner_until;     // power-up mode confirmation blink
static int8_t banner_pad=-1;
#define SHIFT_BIT (1u<<KEY_GLIDE)
#define BANK_BIT (1u<<KEY_WAVE)
#define PLAY_BIT (1u<<KEY_PLAY)
#define LEVEL_CHORD (SHIFT_BIT|BANK_BIT|PLAY_BIT)
#define CHORD_GRACE_MS 120
#define INPUT_CAP 128
struct edge { uint8_t key; bool down; };
static struct edge input[INPUT_CAP];
static uint32_t iw,ir;
static const int8_t bro_keymap[25]={0,1,2,3,-1,10,11,12,13,-1,14,15,16,17,30,18,19,20,21,31,22,23,24,25,32};

bool merged_panel_ready(void) {return !wait_release && !(prefix_wait && merged_millis()-prefix_since<CHORD_GRACE_MS);}
bool merged_bro_visible(void) {return !yummy_visible && merged_panel_ready();}
uint16_t merged_knob(void) {return panel_knob();}
void merged_led(int led,uint8_t level) {leds_set(led,level);}
void merged_midi_send(uint8_t status,uint8_t d1,uint8_t d2) {
  // Yummy-only: StepBro is idle and sends no notes (note-offs still pass so
  // nothing can hang on the way in).
  if(mode==MERGED_MODE_YUMMY && (status&0xF0)==0x90 && d2) return;
  midi_send(status,d1,d2);
}
uint32_t merged_millis(void) {return to_ms_since_boot(get_absolute_time());}
uint32_t merged_micros(void) {return time_us_32();}
uint32_t merged_yummy_keys(void) {return yummy_visible?visible_keys:0;}
uint32_t merged_yummy_pressed(void) {uint32_t p=y_pressed;y_pressed=0;return p;}
uint32_t merged_yummy_released(void) {uint32_t p=y_released;y_released=0;return p;}

void merged_init(void) {
  yummy_visible=wait_release=prefix_wait=false;mode=MERGED_MODE_BOTH;banner_pad=-1;
  physical=visible_keys=y_pressed=y_released=iw=ir=0;
  bro_init();
  ui_set_active(false);
  bro_show();
}
static void cancel_panel(void) {
  // Cancelling both does not stop either sequencer.
  ui_set_active(false);bro_suspend_panel();
  y_pressed=y_released=visible_keys=0;
  ir=iw;prefix_wait=false;
}
static void switch_panel(void) {
  cancel_panel();yummy_visible=!yummy_visible;wait_release=true;
  for(int i=0;i<N_LEDS;i++) leds_set(i,0);
}
uint8_t merged_mode(void) {return mode;}
bool merged_yummy_enabled(void) {return mode!=MERGED_MODE_BRO;}
bool merged_bro_enabled(void) {return mode!=MERGED_MODE_YUMMY;}
uint8_t persist_mode_current(void) {return mode;}
void merged_set_mode(uint8_t m) {
  if(m>MERGED_MODE_YUMMY) m=MERGED_MODE_BOTH;
  mode=m;
  if(m==MERGED_MODE_BRO) yummy_visible=false;
  else if(m==MERGED_MODE_YUMMY) yummy_visible=true;
  if(m==MERGED_MODE_BRO) ui_midi_system(0xFC,0,0);   // Yummy never runs
  audio_mute(ui_yummy_audio_muted()||m==MERGED_MODE_BRO);
  // Same hand-over as the level chord: the panel waits for all keys up.
  cancel_panel();wait_release=true;
  for(int i=0;i<N_LEDS;i++) leds_set(i,0);
}
void merged_boot_mode(uint32_t raw) {
  uint8_t m=persist_saved_mode();
  int held=-1;
  for(int p=0;p<3;p++) if(raw==(1u<<pad_key(p))) held=p;
  if(held>=0) {
    m=held==0?MERGED_MODE_BRO:held==1?MERGED_MODE_YUMMY:MERGED_MODE_BOTH;
    banner_pad=(int8_t)held;banner_until=merged_millis()+1200;
    persist_activity();
  }
  merged_set_mode(m);
}
void merged_midi_system(uint8_t status,uint8_t d1,uint8_t d2) {
  if(merged_bro_enabled()) bro_system(status);
  if(merged_yummy_enabled()) ui_midi_system(status,d1,d2);
}
void merged_midi_in(uint8_t status,uint8_t channel,uint8_t d1,uint8_t d2) {
  if(merged_yummy_enabled()) ui_midi_in(status,channel,d1,d2);
}
static void enqueue(uint32_t bits,bool down) {
  for(int k=0;k<25;k++) if(bits&(1u<<k)) {
    if(bro_keymap[k]<0) continue;
    if(iw-ir>=INPUT_CAP) {cancel_panel();wait_release=true;return;}
    input[iw%INPUT_CAP]=(struct edge){(uint8_t)k,down};iw++;
  }
}
void merged_task_1ms(void) {
  uint32_t pressed=panel_pressed(),released=panel_released();
  physical=panel_keys();
  static uint16_t stored_knob;
  uint16_t new_knob=panel_knob();
  if(pressed||released||abs((int)new_knob-(int)stored_knob)>24){persist_activity();stored_knob=new_knob;}
  if(wait_release) {
    // Gesture is consumed until every held key is released, on either level.
    bool banner=banner_pad>=0 && (int32_t)(merged_millis()-banner_until)<0;
    if(banner_pad>=0) {
      // Power-up confirmation: the chosen pad blinks three times.
      leds_set(banner_pad,banner && (banner_until-merged_millis())%400>=200?255:0);
      if(!banner) banner_pad=-1;
    }
    if(!physical && !banner) {
      wait_release=false;
      ui_set_active(yummy_visible);
      if(!yummy_visible) bro_show();
    }
  } else if(mode==MERGED_MODE_BOTH && (physical&LEVEL_CHORD)==LEVEL_CHORD) {
    switch_panel();
  } else {
    enqueue(pressed,true);enqueue(released,false);
    // The grace period only exists to catch the level chord.
    bool prefix=mode==MERGED_MODE_BOTH && (physical&(BANK_BIT|PLAY_BIT))!=0;
    if(prefix && !prefix_wait) {prefix_wait=true;prefix_since=merged_millis();}
    bool delay=prefix_wait && merged_millis()-prefix_since<CHORD_GRACE_MS;
    if(!delay) {
      uint32_t seen=0;
      while(ir!=iw) {
        struct edge e=input[ir%INPUT_CAP];uint32_t b=1u<<e.key;
        // Keep separate taps of the same key on separate UI ticks.
        if(seen&b) break;
        seen|=b;ir++;
        if(e.down)visible_keys|=b;else visible_keys&=~b;
        if(yummy_visible) {if(e.down)y_pressed|=b;else y_released|=b;}
        else bro_key(bro_keymap[e.key],e.down);
        break; // One edge per UI tick preserves modifier ordering after grace.
      }
      if(!prefix && ir==iw) prefix_wait=false;
    }
  }
  ui_task_1ms(); // audio automation and Yummy transport continue when hidden
  if(yummy_visible && !wait_release && mode==MERGED_MODE_BOTH) {
    // One slow Wave/Bank blink distinguishes the synth editing level. 1.5.1:
    // only with both instruments on; Yummy-only has nothing to tell apart, so
    // Wave shows the waveform as Yummy itself draws it.
    leds_set(LED_WAVE,(merged_millis()/500)%2?220:0);
  }
  persist_task();
  // 1.2.0: saves are silent (no Play blink); errors remain visible through
  // telemetry (Function + Play on the Yummy level).
  leds_task();
}
void merged_task_fast(void) {bro_task();}
