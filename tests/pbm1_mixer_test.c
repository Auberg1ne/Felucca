/* SPDX-License-Identifier: GPL-3.0-only */
/* Real mixer and allocator. Host thread substitutes existing C1 run/join only;
 * receipt writes are staged inside the worker, accepted after successful wait. */
#include "pbm1_host_clock.h"
#include "c1_host.h"
static uint64_t scheduling=14695981039346656037ull;
static unsigned failure_mode,job_mask,job_id;
static void (*job_fn)(uint32_t);
static void job_body(uint32_t arg){
#if FELUCCA_PB_M1
 uint32_t start=PBM_TICKS();pbm_job_begin(job_id);
#endif
 job_fn(arg);
#if FELUCCA_PB_M1
 pbm_job_end(start);
#endif
}
static int run_job(void(*fn)(uint32_t),uint32_t arg){
 scheduling=(scheduling^arg)*1099511628211ull;
 job_fn=fn;job_mask=arg&15u;++job_id;
#if FELUCCA_PB_M1
 pbm_profile.c1_valid=0;
#endif
 if(failure_mode==1)return 0;
 return c1h_run(job_body,arg);
}
static int wait_job(void){c1h_wait();
 if(failure_mode==2)return -1;
#if FELUCCA_PB_M1
 pbm_accept(&pbm_profile,&pbm_receipt,job_id,job_mask);
#endif
 return 0;
}
#undef C1_RUN
#undef C1_WAIT
#define C1_RUN(fn,arg) run_job(fn,arg)
#define C1_WAIT() wait_job()
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <assert.h>
static uint64_t h=14695981039346656037ull;
static void bytes(const void*p,size_t n){const uint8_t*b=p;while(n--)h=(h^*b++)*1099511628211ull;}
int main(int argc,char**argv){
 assert(argc==3);failure_mode=atoi(argv[1]);setenv("C1_MASK",argv[2],1);
 host_tracks_init();song.master_q12=4096;
 for(unsigned t=0;t<4;t++){
  host_preset(&trk[t],ENGI_GRAIN,0);trk[t].p[P_GTYPE]=t;trk[t].p[P_GRC]=75;
  trk[t].p[P_E0]=13;trk[t].p[P_E2]=80;trk[t].p[P_E3]=127;
  trk[t].p[P_REL]=0;trk[t].p[P_ATK]=trk[t].p[P_DEC]=0;trk[t].p[P_SUS]=127;
  gr_part_t*g=gr_of(&trk[t]);gr_reset(g,13,gr_stamp(13));for(unsigned i=0;i<GR_NIDX;i++)gr_build(g,&trk[t]);
 }
 for(unsigned b=0;b<1024;b++){
  for(unsigned t=0;t<4;t++){
   if(!(b%97))trk_note_on(&trk[t],48+3*t,100);
   if(b%97==70)trk_note_off(&trk[t],48+3*t);
   trk[t].p[P_GCUT]=(int)(b%101)-50;trk[t].p[P_GRES]=b%128;
   trk[t].p[P_E3]=b%128;trk[t].p[P_GA]=b%128;trk[t].p[P_GB]=(b*3)%128;
  }
  int32_t out[CTL*2];mix_block(out,CTL);bytes(out,sizeof out);
  bytes(part_cost,sizeof part_cost);bytes(gr_rng,sizeof gr_rng);
  for(unsigned t=0;t<4;t++){gr_part_t*g=gr_of(&trk[t]);for(unsigned j=0;j<GR_NG;j++){bytes(&g->g[j].owner,sizeof g->g[j].owner);bytes(&g->g[j].left,sizeof g->g[j].left);}}
 }
#if FELUCCA_PB_M1
 assert(pbm_profile.stage[PBM_EVENTS].count==1024);
 assert(pbm_profile.stage[PBM_MASTER].count==1024);
 if(failure_mode){assert(!pbm_profile.stage[PBM_JOB].count&&!pbm_profile.c1_valid);}
 else if(job_id)assert(pbm_profile.stage[PBM_JOB].count==job_id);
#endif
 printf("PB mixer audio/RNG/load/cost=%016llx schedule=%016llx jobs=%u\n",(unsigned long long)h,(unsigned long long)scheduling,job_id);
}
