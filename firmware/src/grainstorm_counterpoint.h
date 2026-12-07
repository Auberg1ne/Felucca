/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_COUNTERPOINT
/* Only serialized C0 owns history. A proposal is pure; success commits both
 * source and response. Probability misses and admission failures commit nothing. */
enum {GCP_FOLLOW,GCP_ANSWER,GCP_CONTRAST};
typedef struct {uint8_t source[4],response[4],valid;} gcp_state_t;
static gcp_state_t gcp;
static unsigned ga_admit(unsigned,unsigned,unsigned);
#if FELUCCA_GRAINSTORM_CHAOS
static unsigned ga_admit_pitch(unsigned,unsigned,unsigned,unsigned,unsigned*);
#endif
static void gcp_clear(void){gcp=(gcp_state_t){0};}
static void gcp_scope(unsigned mask)
{
 for(unsigned s=0;s<4;s++)if(mask&((1u<<s)|(1u<<ga.config.target[s]))){
  gcp.valid&=(uint8_t)~(1u<<s);gcp.source[s]=gcp.response[s]=0;
 }
}
static int gcp_configure(const ga_config_t*c)
{
 for(unsigned s=0;s<4;s++)if(c->relation[s]>GCP_CONTRAST||c->interval[s]<-24||c->interval[s]>24)return 0;
 for(unsigned s=0;s<4;s++)if(c->target[s]!=ga.config.target[s]||c->relation[s]!=ga.config.relation[s]||c->interval[s]!=ga.config.interval[s]||
  ((c->mask^ga.config.mask)&((1u<<s)|(1u<<c->target[s])))){
  gcp.valid&=(uint8_t)~(1u<<s);gcp.source[s]=gcp.response[s]=0;
 }
 return 1;
}
static unsigned gcp_pitch(unsigned source,unsigned pitch)
{
 int n=(int)pitch;
 if(ga.config.relation[source]==GCP_ANSWER)n+=ga.config.interval[source];
 else if(ga.config.relation[source]==GCP_CONTRAST&&(gcp.valid>>source&1))n=(int)gcp.response[source]-((int)pitch-(int)gcp.source[source]);
 return n<0?0u:n>127?127u:(unsigned)n;
}
/* Shared admission stays authoritative; optional CHAOS draws only inside it. */
static unsigned __attribute__((noinline)) gcp_admit(unsigned s,unsigned target,unsigned pitch,unsigned velocity)
{
 if(s>=4||pitch>127)return 0;
 unsigned mode=ga.config.relation[s];
#if FELUCCA_GRAINSTORM_CHAOS
 unsigned response=gcp_pitch(s,pitch);
 /* Keep established exact reflection/repetition once CONTRAST has an anchor. */
 unsigned vary=mode!=GCP_CONTRAST||!(gcp.valid>>s&1u);
 unsigned accepted=ga_admit_pitch(target,response,velocity,vary,&response);
#else
 if(mode==GCP_FOLLOW)return ga_admit(target,pitch,velocity);
 unsigned response=gcp_pitch(s,pitch);
 unsigned accepted=ga_admit(target,response,velocity);
#endif
 if(accepted&&mode==GCP_CONTRAST){gcp.source[s]=(uint8_t)pitch;gcp.response[s]=(uint8_t)response;gcp.valid|=(uint8_t)(1u<<s);}
 return accepted;
}
#endif
