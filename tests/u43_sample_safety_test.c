/* SPDX-License-Identifier: GPL-3.0-only */
#define EDITOR_TEST_NO_MAIN 1
#include "editor_test.c"
static const uint8_t *u43_sample_base(void){return host_nor;}
static void reset_flat(void){reset();memcpy(host_nor,u43_factory_data,u43_factory_size);}
static unsigned count;
#define Q(x) do{count++;if(!(x)){fprintf(stderr,"U43 line %u: %s\n",__LINE__,#x);return 2;}}while(0)
static uint8_t header[480],payload[81408],expected[325632],wire[640],saved[0x100000];
static unsigned readfile(const char*p,void*b,unsigned cap){FILE*f=fopen(p,"rb");if(!f)return 0;unsigned n=fread(b,1,cap,f);if(fgetc(f)!=EOF)n=0;fclose(f);return n;}
int main(int argc,char**argv){
 Q(argc==4);unsigned len=readfile(argv[2],payload,sizeof payload),dec=readfile(argv[3],expected,sizeof expected);Q(readfile(argv[1],header,sizeof header)==480&&len&&dec);smp_user_hdr_t h;memcpy(&h,header,480);Q(h.nz==1&&h.data_len==len&&dec==h.zone[0].n*2);Q(smp_user_header_valid(&h,len));
 reset_flat();
 for(unsigned k=0;k<8;k++){
  memcpy(saved,host_nor,sizeof saved);wire[0]=k;wire[1]=len&127;wire[2]=len>>7&127;wire[3]=len>>14&127;host_flash_events_n=0;
  Q(request(11,wire,4)==8&&!host_wire[6]);Q(!usr_nz[k]);
  for(unsigned off=0;off<len;off+=256){unsigned n=len-off<256?len-off:256,at=512+off;wire[0]=k;wire[1]=at&127;wire[2]=at>>7&127;wire[3]=at>>14&127;unsigned packed=pack7(payload+off,n,wire+4);host_flash_events_n=0;Q(request(12,wire,packed+4)==11&&!host_wire[9]);}
  wire[0]=k;unsigned n=1+pack7(header,480,wire+1);host_flash_events_n=0;Q(request(13,wire,n)==8&&!host_wire[6]);Q(!usr_nz[k]); /* END publishes persistently; running map waits for boot. */
  for(unsigned t=0;t<k;t++)Q(!memcmp(saved+smp_user_phys[t],host_nor+smp_user_phys[t],SMP_USER_DATA+len));
  Q(!memcmp(saved,host_nor,SMP_USER_BASE));host_sample_reboot();Q(usr_nz[k]==1&&smp_user_phys[k]);
  voice_t voice={0};for(unsigned i=0;i<h.zone[0].n;i++){int16_t want=(int16_t)(expected[i*2]|expected[i*2+1]<<8);Q(sample_next(&usr_zone[k][0],&voice,0)==want);}
 }
 /* Freeze the actual unsafe admission behavior; this is evidence, not the desired correction. */
 reset_flat();for(unsigned t=0;t<4;t++){set_engine_of(&trk[t],ENGI_GRAIN);trk[t].engine=ENGI_GRAIN;trk[t].p[P_VOICE]=V_POLY;trk[t].p[P_AMODE]=0;trk[t].p[P_AHOLD]=0;}
#if FELUCCA_GRAINSTORM_ALPHA
 ga_play();{int32_t out[CTL*2];mix_block(out,CTL);mix_block(out,CTL);}Q(ga.state==GA_PLAYING&&ow_state.state==OW_OWNED);
 ga.window=1;Q(ot_key_press(0,&trk[0],60));ga.window=0;
#else
 (void)trk_note_on(&trk[0],60,100);
#endif
 unsigned active=0;for(unsigned i=0;i<NVOICE;i++)active+=!!trk[0].v[i].active;Q(active&&!transport_busy());
 wire[0]=0;wire[1]=0;wire[2]=2;wire[3]=0;host_flash_events_n=0;Q(request(11,wire,4)==8&&!host_wire[6]&&host_writes&&host_erases);
 active=0;for(unsigned i=0;i<NVOICE;i++)active+=!!trk[0].v[i].active;Q(active);
#if FELUCCA_GRAINSTORM_ALPHA
 Q(ga.state==GA_PLAYING&&ow_state.state==OW_OWNED);printf("U43 UNSAFE BASELINE OBSERVED: BEGIN writes while GA_PLAYING/OW_OWNED and LIVE voice active\n");
#endif
 printf("U43 native checks=%u eight-slot reboot/decoder parity passed; physical safety gate REQUIRED\n",count);return 0;
}
