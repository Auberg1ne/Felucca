/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_COUNTERPOINT 1
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint32_t duration;uint8_t mask,energy,target[4],link[4],relation[4];int8_t interval[4];} ga_config_t;
static struct {ga_config_t config;} ga;
static unsigned accept=1,calls,last_pitch;
#include "../firmware/src/grainstorm_counterpoint.h"
static unsigned ga_admit(unsigned t,unsigned p,unsigned v){assert(t<4&&p<128&&v&&v<128);calls++;last_pitch=p;return accept;}
int main(void)
{
 unsigned checks=0;
 for(unsigned mode=0;mode<3;mode++)for(unsigned source=0;source<4;source++)for(unsigned p=0;p<128;p++)for(int interval=-24;interval<=24;interval++){
  ga.config.relation[source]=mode;ga.config.interval[source]=(int8_t)interval;gcp_clear();
  int expected=mode==GCP_ANSWER?(int)p+interval:(int)p;expected=expected<0?0:expected>127?127:expected;
  assert(gcp_pitch(source,p)==(unsigned)expected);checks++;
 }
 for(unsigned p=0;p<128;p++)for(unsigned old=0;old<128;old++)for(unsigned response=0;response<128;response++){
  ga.config.relation[0]=GCP_CONTRAST;gcp.valid=1;gcp.source[0]=old;gcp.response[0]=response;
  int expected=(int)response+(int)old-(int)p;expected=expected<0?0:expected>127?127:expected;
  gcp_state_t before=gcp;assert(gcp_pitch(0,p)==(unsigned)expected&&!memcmp(&before,&gcp,sizeof gcp));checks++;
 }
 gcp_clear();ga.config.relation[0]=GCP_CONTRAST;unsigned in[]={60,64,67,65,65},out[]={60,56,53,55,55};
 for(unsigned i=0;i<5;i++){assert(gcp_admit(0,1,in[i],100)&&last_pitch==out[i]);checks++;}
 gcp_state_t old=gcp;accept=0;assert(!gcp_admit(0,1,100,100)&&!memcmp(&old,&gcp,sizeof gcp));accept=1;
 unsigned count=calls;assert(!gcp_admit(4,1,60,100)&&!gcp_admit(0,1,128,100)&&calls==count);
 ga_config_t c=ga.config;c.relation[3]=3;assert(!gcp_configure(&c)&&!memcmp(&old,&gcp,sizeof gcp));
 for(unsigned i=0;i<4;i++){ga.config.target[i]=i;gcp.source[i]=60;gcp.response[i]=50;}gcp.valid=15;gcp_scope(1);assert(gcp.valid==14&&!gcp.source[0]&&!gcp.response[0]&&gcp.source[1]==60);
 printf("P3 strict integer/history checks=%u histories=4 bytes=%zu PASS\n",checks,sizeof gcp);return 0;
}
