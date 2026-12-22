#ifndef MERGED_H
#define MERGED_H
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
void bro_init(void);
void bro_task(void);
void bro_key(int key,bool down);
void bro_system(uint8_t status);
void bro_suspend_panel(void);
void bro_show(void);
bool merged_bro_visible(void);
bool merged_panel_ready(void);
uint16_t merged_knob(void);
void merged_led(int led,uint8_t level);
void merged_midi_send(uint8_t status,uint8_t d1,uint8_t d2);
uint32_t merged_millis(void);
uint32_t merged_micros(void);
uint32_t merged_yummy_keys(void);
uint32_t merged_yummy_pressed(void);
uint32_t merged_yummy_released(void);
void merged_init(void);
void merged_task_1ms(void);
void merged_task_fast(void);
// 1.5.0: instrument mode, chosen by holding pad 1, 2 or 3 at power-up and
// remembered with the saved patterns.
enum {MERGED_MODE_BOTH=0,MERGED_MODE_BRO=1,MERGED_MODE_YUMMY=2};
uint8_t merged_mode(void);
void merged_set_mode(uint8_t mode);
// Call once after persist_init with one fresh panel_scan_raw(): applies the
// remembered mode, or the mode of the single pad 1-3 held at power-up.
void merged_boot_mode(uint32_t raw_keys);
bool merged_yummy_enabled(void);
bool merged_bro_enabled(void);
// Incoming MIDI, routed to the engines the mode keeps.
void merged_midi_system(uint8_t status,uint8_t d1,uint8_t d2);
void merged_midi_in(uint8_t status,uint8_t channel,uint8_t d1,uint8_t d2);
void ui_set_active(bool active);
// 0.3.2: Yummy mutes, toggled from StepBro's Shift+Mute (pads 2 and 3).
void ui_yummy_midi_mute_toggle(void);
void ui_yummy_audio_mute_toggle(void);
bool ui_yummy_midi_muted(void);
bool ui_yummy_audio_muted(void);
#ifdef __cplusplus
}
#endif
#endif
