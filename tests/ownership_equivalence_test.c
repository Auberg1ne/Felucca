/* SPDX-License-Identifier: GPL-3.0-only */
/* Canonical event-by-event functional projection; ignores representation,
 * padding, diagnostic work counters and pending-registry slot ordering. */
#include <stdint.h>
#include <stdio.h>
static void eq_capture(const void*,const void*);
#define IO_EVENT(e,r) eq_capture(e,r)
#define OWNERSHIP_TEST_MAIN ownership_scenarios
#include "ownership_shadow_test.c"
#undef OWNERSHIP_TEST_MAIN
static uint64_t rows[16384];static unsigned nrows;
static uint64_t put(uint64_t h,uint64_t v){for(unsigned b=0;b<8;b++)h=(h^(uint8_t)(v>>(b*8)))*1099511628211ull;return h;}
static void eq_capture(const void*p,const void*q)
{
 (void)p;(void)q;uint64_t h=14695981039346656037ull;Q(nrows<16384);
 for(unsigned i=0;i<OL_REQUESTS;i++){
  ol_request_t*r=&ol_state.request[i];h=put(h,r->ticket);if(!r->ticket)continue;
  h=put(h,r->producer);h=put(h,r->channel);h=put(h,r->key);h=put(h,r->track);h=put(h,r->root);h=put(h,r->n);h=put(h,r->state);h=put(h,r->mode);
  for(unsigned j=0;j<r->n;j++){ol_component_t*c=component(i+1,j);Q(c);h=put(h,c->pitch);h=put(h,c->flags);h=put(h,c->group);h=put(h,c->reason);h=put(h,OL_PENDING_TOKEN(c));}
 }
 for(unsigned g=0;g<OL_GROUPS;g++){ol_group_t*x=&ol_state.group[g];h=put(h,x->mask);h=put(h,x->used);h=put(h,x->track);h=put(h,x->pitch);h=put(h,x->released);h=put(h,ol_state.binding[g].generation);h=put(h,ol_state.binding[g].revision);h=put(h,ol_state.slot_group[g]);}
 for(unsigned t=0;t<NTRK;t++){uint64_t tok[4]={0};unsigned n=0;for(unsigned j=0;j<4;j++){uint64_t v=OL_RETIRED_TOKEN(t,j);if(v&&ol_pending_present(t,v))tok[n++]=v;}for(unsigned i=0;i<n;i++)for(unsigned j=i+1;j<n;j++)if(tok[i]>tok[j]){uint64_t v=tok[i];tok[i]=tok[j];tok[j]=v;}for(unsigned i=0;i<4;i++)h=put(h,tok[i]);}
 h=put(h,ol_state.serial);h=put(h,ol_state.revision);h=put(h,ol_state.last_event);h=put(h,ol_state.decision.revision);h=put(h,ol_state.decision.mask);h=put(h,ol_state.gap_tracks);h=put(h,ol_state.fault);
 rows[nrows++]=h;
}
int main(void)
{
 int result=ownership_scenarios();for(unsigned i=0;i<nrows;i++)printf("EQ %u %016llx\n",i,(unsigned long long)rows[i]);return result;
}
