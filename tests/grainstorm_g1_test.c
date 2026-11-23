/* SPDX-License-Identifier: GPL-3.0-only */
/* Real aeddb4b sequencer. Runner supplies the immutable baseline UI harness.
 * No GRAINSTORM scheduler, state, source or target parameter is implemented. */
#include <stdint.h>
#include <stddef.h>
static uint64_t g1_decodes,g1_allocations;
static int g1_audio;
void *__real_malloc(size_t);void *__real_calloc(size_t,size_t);void *__real_realloc(void*,size_t);void __real_free(void*);
void *__wrap_malloc(size_t n){if(g1_audio)g1_allocations++;return __real_malloc(n);}
void *__wrap_calloc(size_t a,size_t b){if(g1_audio)g1_allocations++;return __real_calloc(a,b);}
void *__wrap_realloc(void*p,size_t n){if(g1_audio)g1_allocations++;return __real_realloc(p,n);}
void __wrap_free(void*p){if(g1_audio)g1_allocations++;__real_free(p);}
#define UI_TEST_NO_MAIN 1
#include G1_UI_SOURCE
#include "grainstorm_g1_trace.h"
static uint64_t checks;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"G1 line %u: %s\n",__LINE__,#x);exit(1);}}while(0)
static void reset_g1(void)
{
    ui_power_on();memset(trk,0,sizeof trk);memset(&midi_clock,0,sizeof midi_clock);memset(&chain,0,sizeof chain);memset(&motion,0,sizeof motion);
    memset(midi_notes,0,sizeof midi_notes);memset(midi_ch,0,sizeof midi_ch);memset(midi_owners,0,sizeof midi_owners);memset(mchord,0,sizeof mchord);
    MOD_W_CLEAR();rng_state=0x1234567u;mod_seed=0x2545f491u;vage=0;
    mi_r=mi_w=midi_in_overflow=0;panic_req=transport_req=aud_req=0;fm1_ms=0;fm1_in.notes=fm1_in.buttons=kb_prev=0;
    song.sel=song.rec=song.playing=0;song.g[G_CLOCK]=0;song.g[G_ROUTE]=0;song.g[G_BPM]=120;song.g[G_SWING]=0;
    song.master_q12=4096;seq_fill=0;
    for(unsigned k=0;k<4;k++){
        track_t*t=&trk[k];for(unsigned id=0;id<P_COUNT;id++)t->p[id]=param_desc_of(ENGI_GRAIN,id)->def;
        host_preset(t,ENGI_GRAIN,k);t->p[P_VOICE]=V_POLY;t->p[P_AMODE]=0;t->p[P_SLEN]=16;t->p[P_SDIV]=2;t->p[P_SGATE]=64;t->p[P_SSWING]=0;t->p[P_SQNT]=1;t->p[P_MUTE]=0;
        for(unsigned s=0;s<NSTEP;s++)t->step[s]=(step_t){{(uint8_t)(48+k)},1,ST_NOTE,0,100,0,0,0};
    }
    g1_trace_n=g1_overflow=0;memset(g1_on_count,0,sizeof g1_on_count);g1_now=0;g1_decodes=g1_allocations=0;
}
static void block_g1(void){g1_audio=1;events_block(CTL);g1_audio=0;g1_now+=CTL;CHECK(!g1_overflow);CHECK(!g1_allocations);CHECK(!g1_decodes);}
static unsigned ons(unsigned track){return g1_on_count[track];}
static unsigned g1_gates(unsigned track,unsigned note){unsigned n=0;for(unsigned i=0;i<NVOICE;i++)n+=trk[track].v[i].gate&&trk[track].v[i].note==note;return n;}
static uint32_t xs(uint32_t x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
static void lengths_and_order(void)
{
    /* Every supported16/32 length against an independent elapsed-sample model. */
    for(unsigned bpm=40;bpm<=240;bpm+=40)for(unsigned base=1;base<=32;base++){
        reset_g1();song.g[G_BPM]=bpm;unsigned len[4]={base,(base*3)%32+1,(base*7)%32+1,32};
        uint32_t period=FS*60u/bpm/4u;for(unsigned k=0;k<4;k++)trk[k].p[P_SLEN]=len[k];seq_start();
        for(unsigned b=0;b<(period*34u+CTL-1)/CTL;b++){
            block_g1();uint32_t idx=b*CTL/period,position=b*CTL%period;
            for(unsigned k=0;k<4;k++){CHECK(trk[k].seq_idx==idx%len[k]);CHECK(trk[k].seq_pos==position);CHECK(ons(k)==idx+1);}
        }
        /* First simultaneous on set is track0,1,2,3; off requests may precede ons. */
        unsigned n=0;for(unsigned i=0;i<g1_trace_n&&g1_trace[i].at==0;i++)if(g1_trace[i].on){CHECK(g1_trace[i].track==n);n++;}CHECK(n==4);
        for(unsigned i=1;i<g1_trace_n;i++)if(g1_trace[i].at==g1_trace[i-1].at)CHECK(g1_trace[i].track>=g1_trace[i-1].track);
        seq_stop();for(unsigned k=0;k<4;k++){CHECK(!trk[k].seq_n);CHECK(!g1_gates(k,48+k));}
    }
}
static void probability(void)
{
    for(unsigned chance=0;chance<=100;chance++){
        reset_g1();step_t*s=&trk[0].step[0];step_set_chance(s,chance);uint32_t expected=rng_state;
        for(unsigned j=0;j<256;j++){
            int miss=0;if(chance<100){expected=xs(expected);miss=expected%100>=chance;}
            CHECK(seq_miss(&trk[0],s,0)==miss);CHECK(rng_state==expected);
        }
    }
    /* Shared legacy RNG: adding another probabilistic lane consumes its draws. */
    reset_g1();step_set_chance(&trk[0].step[0],50);step_set_chance(&trk[1].step[0],50);uint32_t expected=xs(xs(rng_state));
    seq_start();block_g1();CHECK(rng_state==expected);
}
static void ratchets_conditions(void)
{
    for(unsigned hits=1;hits<=4;hits++){
        reset_g1();for(unsigned k=0;k<4;k++){trk[k].p[P_SLEN]=1;step_set_ratchet(&trk[k].step[0],hits);}
        uint32_t period=div_samples(2);seq_start();for(unsigned b=0;b*CTL<period;b++)block_g1();
        for(unsigned k=0;k<4;k++){
            CHECK(ons(k)==hits);unsigned n=0;
            for(unsigned i=0;i<g1_trace_n;i++)if(g1_trace[i].on&&g1_trace[i].track==k){uint64_t at=(uint64_t)n*(period/hits);CHECK(g1_trace[i].at>=at&&g1_trace[i].at-at<CTL);n++;}
        }
    }
    static const unsigned g1_a[9]={1,2,1,2,3,1,2,3,4},g1_b[9]={2,2,3,3,3,4,4,4,4};
    for(unsigned cond=0;cond<=NCOND;cond++)for(unsigned loop=0;loop<12;loop++)for(unsigned fill=0;fill<2;fill++){
        reset_g1();track_t*t=&trk[0];step_t*s=&t->step[0];t->cond_loop=loop;seq_fill=fill;if(cond)step_set_chance_v(s,100+cond);
        int expected=cond==COND_FILL?!fill:cond==COND_NFILL?fill:cond?(loop%g1_b[cond-1]!=g1_a[cond-1]-1):0;
        uint32_t seed=rng_state;CHECK(seq_miss(t,s,0)==expected);CHECK(seed==rng_state);
    }
    /* A ratchet rolls chance once, not per hit. */
    reset_g1();for(unsigned k=0;k<4;k++){trk[k].p[P_SLEN]=1;step_set_chance(&trk[k].step[0],50);step_set_ratchet(&trk[k].step[0],4);}
    uint32_t seed=rng_state;for(unsigned k=0;k<4;k++)seed=xs(seed);seq_start();uint32_t period=div_samples(2);for(unsigned b=0;b*CTL<period;b++)block_g1();CHECK(rng_state==seed);
}
static void swing_tempo(void)
{
    for(unsigned sw=0;sw<=100;sw+=25){
        reset_g1();song.g[G_SWING]=sw/2;for(unsigned k=0;k<4;k++)trk[k].p[P_SSWING]=sw-sw/2;
        seq_start();uint32_t pos=0,idx=0;
        for(unsigned b=0;b<4000;b++){
            if(b==1500)song.g[G_BPM]=240;if(b==3000)song.g[G_BPM]=80;
            uint32_t period=FS*60u/(unsigned)song.g[G_BPM]/4u;uint32_t delta=sw*period/250;
            if(b){pos+=CTL;while(pos>=period+(idx%2?0u-delta:delta)){pos-=period+(idx%2?0u-delta:delta);idx++;}}
            block_g1();for(unsigned k=0;k<4;k++){CHECK(trk[k].seq_idx==idx%16);CHECK(trk[k].seq_pos==pos);}
        }
    }
}
static void odd_length_swing(void)
{
    reset_g1();unsigned lengths[4]={3,5,7,16},idx[4]={0},entered[4]={1,1,1,1};uint32_t pos[4]={0};
    uint32_t period=div_samples(2),delta=period*100u/250u;
    for(unsigned k=0;k<4;k++){trk[k].p[P_SLEN]=lengths[k];trk[k].p[P_SSWING]=100;}
    seq_start();
    for(unsigned b=0;b<4000;b++){
        for(unsigned k=0;k<4;k++)if(b){pos[k]+=CTL;while(pos[k]>=period+(idx[k]%2?0u-delta:delta)){pos[k]-=period+(idx[k]%2?0u-delta:delta);idx[k]=(idx[k]+1)%lengths[k];entered[k]++;}}
        block_g1();for(unsigned k=0;k<4;k++){CHECK(trk[k].seq_idx==idx[k]);CHECK(trk[k].seq_pos==pos[k]);CHECK(ons(k)==entered[k]);}
    }
    CHECK(entered[0]!=entered[3]);
    puts("KNOWN SEMANTIC: swing parity follows local step index; odd pattern lengths repeat the long step at wrap");
}
static void external_clock(void)
{
    for(unsigned clock=1;clock<=2;clock++){
        reset_g1();song.g[G_CLOCK]=clock;unsigned len[4]={3,5,7,16};for(unsigned k=0;k<4;k++)trk[k].p[P_SLEN]=len[k];
        /* events_block owns transport and pulse conversion; no private clock. */
        midi_enqueue(0x0fu|(0xfau<<8),clock);block_g1();CHECK(song.playing);
        for(unsigned pulse=0;pulse<97;pulse++){
            fm1_ms=pulse*21; midi_enqueue(0x0fu|(0xf8u<<8),clock);block_g1();
            CHECK(midi_clock.pos==pulse*1000u);
            unsigned step=pulse/6;
            for(unsigned k=0;k<4;k++){CHECK(trk[k].seq_idx==step%len[k]);CHECK(trk[k].seq_pos==trk[0].seq_pos);}
        }
        midi_enqueue(0x0fu|(0xfcu<<8),clock);block_g1();CHECK(!song.playing);for(unsigned k=0;k<4;k++)CHECK(!trk[k].seq_n);
        midi_enqueue(0x0fu|(0xfbu<<8),clock);block_g1();CHECK(song.playing);
        fm1_ms+=501;block_g1();CHECK(!song.playing);
    }
}
static void midi_ownership(void)
{
    /* Distinct notes coexist; stop releases sequencer note, not unrelated MIDI. */
    reset_g1();track_t*t=&trk[0];midi_event(0x90,0,72,100);CHECK(midi_note_held(t,72)&&g1_gates(0,72));seq_start();block_g1();CHECK(g1_gates(0,48)&&g1_gates(0,72));seq_stop();CHECK(!g1_gates(0,48)&&g1_gates(0,72));midi_event(0x80,0,72,0);CHECK(!g1_gates(0,72));
    /* Confirmed limitation, deliberately asserted as evidence, not success of ownership. */
    reset_g1();midi_event(0x90,0,48,100);CHECK(midi_note_held(t,48)&&g1_gates(0,48));seq_start();block_g1();CHECK(g1_gates(0,48));
    for(unsigned b=0;b<1000&&t->seq_n;b++)block_g1();CHECK(!t->seq_n);CHECK(midi_note_held(t,48));CHECK(!g1_gates(0,48));
    /* Reverse direction: a MIDI off does not recognize an owned SEQ note. */
    reset_g1();seq_start();block_g1();CHECK(t->seq_n&&g1_gates(0,48));midi_event(0x90,0,48,100);midi_event(0x80,0,48,0);CHECK(t->seq_n&&!g1_gates(0,48));
    printf("KNOWN LIMITATION: SEQ gate-off releases same-pitch MIDI voice while MIDI ownership remains held\n");
}
static uint64_t replay(unsigned seed,int dump)
{
    reset_g1();rng_state=seed;for(unsigned k=0;k<4;k++){trk[k].p[P_SLEN]=3+k*4;for(unsigned s=0;s<NSTEP;s++){step_set_chance(&trk[k].step[s],50+k*10);step_set_ratchet(&trk[k].step[s],1+(s%4));}}
    seq_start();uint64_t h=14695981039346656037ull;
    for(unsigned b=0;b<5000;b++){
        block_g1();for(unsigned k=0;k<4;k++){h=(h^trk[k].seq_idx)*1099511628211ull;h=(h^trk[k].seq_pos)*1099511628211ull;h=(h^trk[k].seq_n)*1099511628211ull;for(unsigned v=0;v<NVOICE;v++){h=(h^trk[k].v[v].age)*1099511628211ull;h=(h^trk[k].v[v].gate)*1099511628211ull;}}
        h=(h^rng_state)*1099511628211ull;
    }
    if(dump)printf("state=%016llx rng=%08x decodes=%llu allocations=%llu\n",(unsigned long long)h,rng_state,(unsigned long long)g1_decodes,(unsigned long long)g1_allocations);
    return h;
}
int main(int argc,char**argv)
{
    if(argc==2){replay(12345,1);return 0;}
    CHECK(P_COUNT==119&&MS_N==11&&MD_N==30&&NTRK==4&&CTL==32);
    lengths_and_order();probability();ratchets_conditions();swing_tempo();odd_length_swing();external_clock();midi_ownership();uint64_t a=replay(12345,0),b=replay(12345,0);CHECK(a==b);CHECK(a!=replay(54321,0));
    printf("GRAINSTORM G1: %llu checks passed; zero scheduling allocations/ADPCM calls; legacy shared-RNG and same-pitch ownership limitations retained\n",(unsigned long long)checks);return 0;
}
