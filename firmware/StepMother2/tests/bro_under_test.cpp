#include "../src/stepbro.cpp"
extern "C" {
int test_bro_step(int slot,int voice,int step) {return bro::state.slots[slot].steps[voice][step];}
int test_bro_playhead(void) {return bro::playhead;}
int test_bro_local_stopped(void) {return bro::locallyStopped;}
int test_bro_active_slot(void) {return bro::activeSlot[0];}
int test_bro_chain_on(void) {return bro::chainOn[0];}
int test_bro_gate(int slot) {return bro::state.slots[slot].gatePercent;}
int test_bro_stream_muted(void) {return bro::streamMuted[0];}
int test_bro_resume_pending(void) {return bro::resumePending;}
int test_bro_loop_len(void) {return bro::globalLoopLen();}
void test_bro_clear(int slot) {memset(bro::state.slots[slot].steps,0,sizeof(bro::state.slots[slot].steps));for(int v=0;v<32;v++)bro::mutedVoice[slot][v]=false;bro::recalcHasContent(slot);bro::recalcLoopLength();}
int test_bro_channel(void) {return bro::state.streamChannel[0];}
int test_bro_chain_editing(void) {return bro::chainEditing;}
int test_bro_chain_length(void) {return bro::chainLen[0];}
int test_bro_recording(void) {return bro::recordArmed;}
int test_bro_last_step(void) {return bro::lastTriggeredStep;}
int test_bro_selected_pad(void) {return bro::lastSelectedVoice[0]-bro::noteBankWindow[0]*16;}
int test_bro_grid_note(void) {return bro::gridMode==bro::MODE_NOTE;}
int test_bro_voice_vel(int v) {return bro::voiceVelocity[v];}
int test_bro_density(void) {return bro::densityLevel;}
int test_bro_swing(void) {return bro::state.slots[bro::activeSlot[0]].shuffle;}
int test_bro_held_live(int v){return bro::voiceHeldLive[0][v];}
int test_bro_loop_mask(void){return bro::loopPadsMask;}
void test_bro_seed(int slot,int voice,int step,int vel) {bro::state.slots[slot].steps[voice][step]=vel;bro::recalcHasContent(slot);bro::recalcLoopLength();}
}
extern "C" int test_bro_muted(int v){return bro::mutedVoice[bro::activeSlot[0]][v];}
