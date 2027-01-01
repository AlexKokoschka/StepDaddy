#include "../src/ui.c"
int test_yummy_active(void) {return panel_active;}
int test_yummy_wave(void) {return params.wave;}
int test_yummy_page(void) {return page;}
int test_yummy_playing(void) {return playing;}
int test_yummy_held(void) {return n_held;}
int test_yummy_recording(void) {return rec_armed;}
int test_yummy_poly(void) {return pat()->poly;}
void test_yummy_poly_set(void) {pat()->poly=1;}

int test_yummy_auto_armed(void) {return auto_armed;}
int test_yummy_auto_count(void) {int n=0;for(int a=0;a<AUTO_PARAMS;a++)for(int st=0;st<SEQ_STEPS;st++)if(autom[edit_slot][a][st]!=AUTO_NONE)n++;return n;}

float test_yummy_mix(void){return params.distortion;}
float test_yummy_drive(void){return params.dist_drive;}
int test_yummy_dist_type(void){return params.dist_type;}
void test_yummy_drive_set(float x){params.dist_drive=x;params_dirty=true;}

// 0.3.2
void test_yummy_set_scale(int sc){set_scale((seq_scale_t)sc);}
int test_yummy_scale(void){return scale;}
int test_yummy_root(void){return root;}
void test_yummy_note_out(int n,int vel){note_out((uint8_t)n,(uint8_t)vel);}
int test_yummy_midi_out(void){return midi_out;}
void test_yummy_set_midi_out(int on){midi_out=(uint8_t)(on!=0);}
int test_yummy_channel(void){return midi_channel;}
int test_yummy_lead(void){return midi_lead;}
// 1.2.0
int test_yummy_head(void){return seq_playhead;}
int test_yummy_oct(void){return entry_oct;}
int test_yummy_fn_sel(void){return fn_sel;}
int test_yummy_chain_len(void){return ui_chain_len;}
int test_yummy_chain_at(int i){return ui_chain[i];}
int test_yummy_edit_slot(void){return edit_slot;}
int test_yummy_chain_entry(void){return chain_entry;}
int test_yummy_step_pitch(int st){uint8_t n[SEQ_MAX_NOTES];int c=seq_step_get(pat(),&pat()->steps[st],n);return c?n[0]:-1;}
// 1.5.1
void test_yummy_select(int slot){edit_slot=(uint8_t)slot;seq_pattern_next=edit_slot;key_sync();}
void test_yummy_set_root(int r){set_root(r);}
int test_yummy_pat_scale(int slot){return pat_scale[slot];}
int test_yummy_pat_root(int slot){return pat_root[slot];}
int test_yummy_shift(int slot){return seq_key_shifts[slot];}
void test_yummy_auto_put(int slot,int a,int st,int v){autom[slot][a][st]=(uint8_t)v;}
void test_yummy_auto_clear(void){memset(autom,AUTO_NONE,sizeof(autom));}
float test_yummy_cutoff(void){return params.cutoff;}
void test_yummy_turn_cutoff(float v){knob_set(FP_CUTOFF,v);}
int test_yummy_cur(void){return seq_pattern_cur;}
