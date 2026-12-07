/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_CONDUCTOR 1
#include <assert.h>
#include <stdio.h>
#include "../firmware/src/grainstorm_focus.h"
int main(void){unsigned checks=0;
 for(unsigned link=0;link<128;link++)for(unsigned f=0;f<128;f++){
  unsigned expected=0,product=0;for(unsigned i=0;i<f;i++)product+=link;while(product>=127){expected++;product-=127;}
  assert(gf_link(link,f)==expected&&expected<=link);if(f)assert(gf_link(link,f)>=gf_link(link,f-1));checks++;
 }
 for(unsigned link=0;link<128;link++){assert(gf_link(link,127)==link&&gf_link(link,0)==0);}
 printf("P4 strict scaling %u combinations; neutral, zero, monotonic and bounds PASS\n",checks);return 0;}
