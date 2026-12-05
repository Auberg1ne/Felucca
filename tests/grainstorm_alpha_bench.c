/* SPDX-License-Identifier: GPL-3.0-only */
/* Native audio-time clock; target uses the existing TIMER5 millisecond clock. */
#define GA_MILLIS() ((uint32_t)(((uint64_t)ga.now*1000u)/FS))
#define main a1_hostsim_main
#include "hostsim.c"
#undef main
#include <assert.h>
int main(int argc,char**argv)
{
 assert(argc==3);unsigned tracks=atoi(argv[1]),active=atoi(argv[2]);assert(tracks==1||tracks==4);
 host_tracks_init();song.master_q12=4096;song.g[G_ROUTE]=0;
 for(unsigned k=0;k<4;k++){
  host_preset(&trk[k],ENGI_GRAIN,0);trk[k].p[P_GTYPE]=k;trk[k].p[P_VOICE]=V_POLY;
  trk[k].p[P_ATK]=trk[k].p[P_DEC]=trk[k].p[P_REL]=0;trk[k].p[P_SUS]=127;trk[k].p[P_LEVEL]=100;
  trk[k].p[P_E0]=13;gr_part_t*g=gr_of(&trk[k]);gr_reset(g,13,gr_stamp(13));for(unsigned i=0;i<GR_NIDX;i++)gr_build(g,&trk[k]);
 }
#if FELUCCA_GRAINSTORM_ALPHA
 ga_config_t c={FS/4,15,active?127:0,{1,2,3,0},{127,127,127,127}};assert(ga_configure(&c));assert(ga_seed(0x12345678));ga_play();
#else
 (void)active;assert(ow_activate()==OW_PENDING);
#endif
 int32_t out[CTL*2];mix_block(out,CTL);assert(ow_state.state==OW_OWNED);
 uint64_t hash=14695981039346656037ull;const unsigned loops=32768;clock_t t=clock();
 for(unsigned b=0;b<loops;b++){
  for(unsigned k=0;k<tracks;k++){
   if(!(b%151))midi_in_q[mi_w++%MQ]=0x09u|(0x90u+k)<<8|(48u+b/151%12)<<16|100u<<24;
   if(b%151==100)midi_in_q[mi_w++%MQ]=0x08u|(0x80u+k)<<8|(48u+b/151%12)<<16;
  }
  mix_block(out,CTL);for(unsigned i=0;i<CTL*2;i++)hash=(hash^(uint32_t)out[i])*1099511628211ull;
 }
 double ns=1e9*(double)(clock()-t)/CLOCKS_PER_SEC/(loops*CTL);
 printf("ns_frame=%.3f pcm=%016llx",ns,(unsigned long long)hash);
#if FELUCCA_GRAINSTORM_ALPHA
 printf(" attempts=%u accept=%u state=%zu",ga.attempts,ga.accepted,sizeof ga);
#endif
 puts("");
}
