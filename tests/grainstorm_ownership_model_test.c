/* SPDX-License-Identifier: GPL-3.0-only */
#include "grainstorm_ownership_model.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
static unsigned long long checks,events,max_operations;
static int modeled_audio;static unsigned allocations;
static const char *max_expression="none";
static unsigned context_mode,context_seed,context_step,max_mode,max_seed,max_step;
void *__real_malloc(size_t);void *__real_calloc(size_t,size_t);void *__real_realloc(void*,size_t);void __real_free(void*);
void *__wrap_malloc(size_t n){if(modeled_audio)allocations++;return __real_malloc(n);}
void *__wrap_calloc(size_t n,size_t z){if(modeled_audio)allocations++;return __real_calloc(n,z);}
void *__wrap_realloc(void*p,size_t n){if(modeled_audio)allocations++;return __real_realloc(p,n);}
void __wrap_free(void*p){if(modeled_audio)allocations++;__real_free(p);}
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"ownership model %u: %s\n",__LINE__,#x);exit(1);}}while(0)
static om_model m,copy;
static void valid(void){CHECK(om_invariants(&m));CHECK(!allocations);}
#define CALL(expr) do{uint64_t before=m.operations;modeled_audio=1;expr;modeled_audio=0;uint64_t delta=m.operations-before;if(delta>max_operations){max_operations=delta;max_expression=#expr;max_mode=context_mode;max_seed=context_seed;max_step=context_step;}CHECK(delta<=65536u);events++;valid();}while(0)
static void setup(unsigned mode,unsigned priority){om_init(&m);context_mode=mode;context_seed=context_step=0;allocations=0;for(unsigned t=0;t<OM_TRACKS;t++){CHECK(om_config(&m,t,mode,priority)==OM_OK);CHECK(om_enable(&m,t,1)==OM_OK);}valid();}
static om_result on(unsigned t,unsigned o,unsigned key,unsigned pitch,unsigned ch){om_result r;CALL(r=om_on(&m,t,o,key,pitch,ch));return r;}
static void off(uint64_t id){CALL((void)om_off(&m,id));}
static unsigned gated(unsigned t){unsigned n=0;for(unsigned i=0;i<OM_SLOTS;i++)n+=m.voice[t][i].active==1&&m.voice[t][i].gate;return n;}
static void finish(unsigned t){for(unsigned i=0;i<OM_SLOTS;i++){uint64_t g=m.voice[t][i].generation;CALL(om_complete(&m,t,i,g));}}
static void overlap(void)
{
    for(unsigned mode=OM_POLY;mode<=OM_UNISON;mode++)for(unsigned order=0;order<2;order++)for(unsigned pedal=0;pedal<2;pedal++){
        setup(mode,OM_LAST);om_result a=on(0,OM_LIVE,60,60,0),b=on(0,OM_GEN,1,60,255);CHECK(a.status==OM_OK&&b.status==OM_OK);unsigned n=gated(0);CHECK(n==(mode==OM_UNISON?3u:1u));
        if(pedal)CALL(om_pedal(&m,0,1));
        off(order?a.id:b.id);CHECK(gated(0)==n);off(order?b.id:a.id);
        if(pedal){CHECK(gated(0)==n);CALL(om_pedal(&m,0,0));}CHECK(!gated(0));
        off(a.id);off(b.id);CHECK(!gated(0));
    }
    for(unsigned mode=0;mode<4;mode++){
        setup(mode,OM_LAST);om_result a=on(0,OM_LIVE,60,60,0),b=on(0,OM_LIVE,60,60,1);off(a.id);CHECK(gated(0));off(b.id);CHECK(!gated(0));
        setup(mode,OM_LAST);a=on(0,OM_LIVE,60,60,0);CALL(om_pedal(&m,0,1));off(a.id);b=on(0,OM_LIVE,60,60,0);CHECK(b.id!=a.id);off(a.id);CHECK(gated(0));off(b.id);CHECK(gated(0));CALL(om_pedal(&m,0,0));CHECK(!gated(0));
    }
}
static unsigned permutation[5];
static void permutations(unsigned mode,unsigned depth,unsigned used)
{
    if(depth<5){for(unsigned i=0;i<5;i++)if(!(used&(1u<<i))){permutation[depth]=i;permutations(mode,depth+1,used|(1u<<i));}return;}
    setup(mode,OM_LAST);om_result r[5];
    r[0]=on(0,OM_LIVE,60,60,0);r[1]=on(0,OM_LIVE,60,60,1);r[2]=on(0,OM_GEN,1,60,255);r[3]=on(0,OM_ARP,1,60,255);r[4]=on(0,OM_LOCAL,1,60,255);
    for(unsigned i=0;i<5;i++){CHECK(r[i].status==OM_OK);off(r[permutation[i]].id);CHECK(gated(0)==(i==4?0u:mode==OM_UNISON?3u:1u));}
}
static void simultaneous_and_burst(void)
{
    for(unsigned mode=0;mode<4;mode++){
        setup(mode,OM_LAST);om_result live[4],seq[4];for(unsigned t=0;t<4;t++){live[t]=on(t,OM_LIVE,t,60,t);seq[t]=on(t,OM_GEN,1,60,255);CHECK(live[t].status==OM_OK&&seq[t].status==OM_OK);}
        for(unsigned t=0;t<4;t++){CHECK(gated(t));CALL(om_stop(&m,t,0));CHECK(gated(t));}for(unsigned t=0;t<4;t++){off(live[t].id);CHECK(!gated(t));}
        setup(mode,OM_LAST);for(unsigned i=0;i<OM_REQUESTS;i++)CHECK(on(i%4,OM_LIVE,i,20+i,0).status==OM_OK);
        CALL(om_pedal(&m,0,1));CALL(om_cc123(&m,0));CALL(om_pedal(&m,0,0));for(unsigned t=0;t<4;t++)CHECK(!gated(t));
    }
}
static void priorities(void)
{
    for(unsigned mode=OM_MONO;mode<=OM_UNISON;mode++)for(unsigned priority=0;priority<3;priority++){
        setup(mode,priority);om_result low=on(0,OM_LIVE,1,48,0),high=on(0,OM_GEN,1,72,255);unsigned selected=priority==OM_LOW?48:72;CHECK(om_members(&m,0,selected));
        off(high.id);CHECK(om_members(&m,0,48));off(low.id);CHECK(!gated(0));
        setup(mode,priority);for(unsigned p=40;p<49;p++)CHECK(on(0,OM_GEN,p,p,255).status==OM_OK);CHECK(m.track[0].n==8);CHECK(m.request[0].flags&OM_LOST);
    }
}
static void generations(void)
{
    for(unsigned mode=0;mode<4;mode++){
        setup(mode,OM_LAST);om_result old=on(0,OM_GEN,1,60,255);uint64_t gen=m.voice[0][0].generation;off(old.id);CHECK(!gated(0));om_result fresh=on(0,OM_GEN,1,60,255);CHECK(fresh.id!=old.id);unsigned n=gated(0);CALL(om_complete(&m,0,0,gen));off(old.id);CHECK(gated(0)==n);
        /* Steal each member of the group; old claims stay silent and do not
         * reclaim a later GEN request when it is released. */
        for(unsigned s=0;s<OM_CAP;s++)if(m.voice[0][s].active)CALL(om_steal(&m,0,s));CHECK(!gated(0));
        om_result live=on(0,OM_LIVE,60,60,0);CHECK(gated(0));off(fresh.id);CHECK(gated(0));off(live.id);CHECK(!gated(0));
        CALL(om_reset(&m,0));CHECK(om_enable(&m,0,1)==OM_OK);om_result reset=on(0,OM_GEN,1,60,255);off(fresh.id);CALL(om_complete(&m,0,0,gen));CHECK(gated(0));off(reset.id);CHECK(!gated(0));
    }
}
static void pending(void)
{
    for(unsigned mode=0;mode<4;mode++){
        setup(mode,OM_LAST);CALL(om_wait(&m,0));om_result a=on(0,OM_LIVE,60,60,0),b=on(0,OM_GEN,1,60,255);CHECK(!gated(0));off(b.id);CALL(om_engine_commit(&m,0));CHECK(gated(0));off(a.id);CHECK(!gated(0));
        setup(mode,OM_LAST);CALL(om_wait(&m,0));a=on(0,OM_LIVE,60,60,0);CALL(om_pedal(&m,0,1));off(a.id);b=on(0,OM_GEN,1,60,255);CALL(om_pedal(&m,0,0));CALL(om_engine_commit(&m,0));CHECK(gated(0));off(b.id);CHECK(!gated(0));
    }
    setup(OM_POLY,OM_LAST);CALL(om_wait(&m,0));for(unsigned i=0;i<OM_QUEUE;i++)CHECK(on(0,OM_GEN,i,60+i,255).status==OM_OK);copy=m;CHECK(on(0,OM_GEN,99,100,255).status==OM_FULL);CHECK(m.next_request==copy.next_request);CHECK(!memcmp(m.request,copy.request,sizeof m.request));CALL(om_reset(&m,0));
    setup(OM_UNISON,OM_LAST);for(unsigned i=0;i<32;i++){CHECK(on(0,OM_LIVE,60,60,0).status==OM_OK);CHECK(gated(0)==3);}
    /* Same source repeated in a full queue replaces its own receipt only. */
    CALL(om_enable(&m,0,1));CALL(om_wait(&m,0));uint64_t first=0;for(unsigned i=0;i<OM_QUEUE;i++){om_result r=on(0,OM_GEN,i,60+i,255);if(!i)first=r.id;}
    CHECK(on(0,OM_GEN,0,60,255).status==OM_OK);off(first);CALL(om_engine_commit(&m,0));CHECK(gated(0)<=OM_CAP);
}
static void controls(void)
{
    for(unsigned mode=0;mode<4;mode++){
        setup(mode,OM_LAST);om_result l=on(0,OM_LIVE,60,60,0),g=on(0,OM_GEN,1,60,255),local=on(0,OM_LOCAL,1,60,255);CALL(om_pedal(&m,0,1));CALL(om_cc123(&m,0));CHECK(gated(0));CALL(om_stop(&m,0,0));CHECK(gated(0));CALL(om_pedal(&m,0,0));CHECK(gated(0));off(local.id);CHECK(!gated(0));off(l.id);off(g.id);
        setup(mode,OM_LAST);l=on(0,OM_LIVE,60,60,0);g=on(0,OM_GEN,1,60,255);CALL(om_disable(&m,0));CHECK(m.track[0].gate==OM_DRAIN&&gated(0));CHECK(on(0,OM_GEN,2,62,255).status==OM_DISABLED);off(l.id);CHECK(m.track[0].gate==OM_DRAIN);finish(0);CHECK(m.track[0].gate==OM_OFF);
        setup(mode,OM_LAST);l=on(0,OM_LIVE,60,60,0);g=on(1,OM_GEN,1,60,255);CALL(om_reset(&m,0));CHECK(!gated(0)&&gated(1));off(l.id);CHECK(gated(1));off(g.id);
    }
    setup(OM_POLY,OM_LAST);om_result old=on(0,OM_GEN,1,60,255),survivor=on(1,OM_LIVE,60,60,0);uint64_t gen=m.voice[0][0].generation;
    CALL(om_cc120(&m,0));CHECK(m.track[0].gate==OM_OWNED&&!gated(0)&&gated(1));om_result fresh=on(0,OM_GEN,1,60,255);CHECK(fresh.status==OM_OK);off(old.id);CALL(om_complete(&m,0,0,gen));CHECK(gated(0));CALL(om_panic(&m,0));CHECK(!gated(0)&&gated(1));off(fresh.id);off(survivor.id);
    /* Stop source scope, CC123 channel scope, repeated MIDI after track switch. */
    setup(OM_POLY,OM_LAST);om_result a=on(0,OM_LIVE,60,60,0),b=on(0,OM_ARP,1,60,255);CALL(om_stop(&m,0,0));CHECK(gated(0));off(a.id);CHECK(gated(0));CALL(om_stop(&m,0,1));CHECK(!gated(0));off(b.id);
    setup(OM_POLY,OM_LAST);a=on(0,OM_LIVE,60,60,0);b=on(1,OM_LIVE,60,60,0);CHECK(!gated(0)&&gated(1));off(a.id);CHECK(gated(1));CALL(om_cc123(&m,1));CHECK(gated(1));CALL(om_cc123(&m,0));CHECK(!gated(1));off(b.id);
}
static void wire_keys(void)
{
    setup(OM_POLY,OM_LAST);om_result a=on(0,OM_LIVE,60,60,0),b=on(1,OM_GEN,60,60,255);
    CALL((void)om_key_up(&m,1,OM_LIVE,60,0));CHECK(!gated(0)&&gated(1));off(a.id);CHECK(gated(1));off(b.id);
    setup(OM_POLY,OM_LAST);a=on(0,OM_LIVE,60,60,0);b=on(0,OM_LIVE,60,60,0);off(a.id);CHECK(gated(0));CALL((void)om_key_up(&m,0,OM_LIVE,60,0));CHECK(!gated(0));
    /* A refused repeat into a full destination queue retains the old accepted
     * request atomically; key-up still resolves its original track. */
    setup(OM_POLY,OM_LAST);a=on(0,OM_LIVE,60,60,0);CALL(om_wait(&m,1));for(unsigned i=0;i<OM_QUEUE;i++)CHECK(on(1,OM_GEN,i,70+i,255).status==OM_OK);
    CHECK(on(1,OM_LIVE,60,60,0).status==OM_FULL);CHECK(gated(0));CALL((void)om_key_up(&m,1,OM_LIVE,60,0));CHECK(!gated(0));off(a.id);
    setup(OM_POLY,OM_LAST);CALL(om_wait(&m,0));a=on(0,OM_GEN,1,60,255);CHECK(a.disposition==OM_PENDING&&!a.members);CALL(om_engine_commit(&m,0));CHECK(gated(0));
    setup(OM_MONO,OM_LOW);a=on(0,OM_LIVE,48,48,0);b=on(0,OM_GEN,1,72,255);CHECK(a.disposition==OM_BOUND&&b.disposition==OM_CANDIDATE&&!b.members);off(a.id);CHECK(gated(0));off(b.id);
}
static void bounds(void)
{
    om_init(&m);copy=m;CHECK(on(0,OM_GEN,1,60,255).status==OM_DISABLED);CHECK(!memcmp(&copy,&m,sizeof m));CHECK(om_enable(&m,0,0)==OM_BUSY);CHECK(!memcmp(&copy,&m,sizeof m));
    setup(OM_POLY,OM_LAST);copy=m;CALL(om_steal(&m,0,7));CHECK(!memcmp(&copy,&m,sizeof m));m.track[0].muted=1;copy=m;CHECK(on(0,OM_LIVE,60,60,0).status==OM_BUSY);CHECK(!memcmp(&copy,&m,sizeof m));m.track[0].muted=0;
    CHECK(on(4,OM_GEN,1,60,255).status==OM_INVALID);CHECK(on(0,OM_LIVE,60,128,0).status==OM_INVALID);CHECK(on(0,OM_LIVE,60,60,16).status==OM_INVALID);
    m.next_request=UINT64_MAX;copy=m;CHECK(on(0,OM_GEN,1,60,255).status==OM_EXHAUSTED);CHECK(!memcmp(&copy,&m,sizeof m));m.next_request=0;m.next_generation=UINT64_MAX-2;copy=m;CHECK(on(0,OM_GEN,1,60,255).status==OM_EXHAUSTED);CHECK(!memcmp(&copy,&m,sizeof m));
    setup(OM_POLY,OM_LAST);for(unsigned i=0;i<OM_REQUESTS;i++)CHECK(on(i%4,OM_GEN,i,40+i%40,255).status==OM_OK);copy=m;CHECK(on(0,OM_GEN,999,120,255).status==OM_FULL);CHECK(m.next_request==copy.next_request);CHECK(!memcmp(m.request,copy.request,sizeof m.request));
}
static void producer_scopes(void)
{
 for(unsigned mode=0;mode<4;mode++){
  setup(mode,OM_LAST);om_result l=on(0,OM_LIVE,60,60,0),q=on(0,OM_GEN,1,60,255),s=on(0,OM_STORM,1,60,255);
  CHECK(l.status==OM_OK&&q.status==OM_OK&&s.status==OM_OK);uint64_t oldstorm=s.id;s=on(0,OM_STORM,1,60,255);off(oldstorm);CHECK(gated(0));CALL(om_stop_storm(&m,0));CHECK(gated(0));off(s.id);CHECK(gated(0));off(l.id);CHECK(gated(0));off(q.id);CHECK(!gated(0));
  setup(mode,OM_LAST);q=on(0,OM_GEN,1,60,255);s=on(0,OM_STORM,1,60,255);CALL(om_stop(&m,0,0));CHECK(gated(0));off(q.id);CHECK(gated(0));off(s.id);CHECK(!gated(0));
  setup(mode,OM_LAST);for(unsigned i=0;i<OM_REQUESTS;i++)CHECK(on(0,OM_STORM,i,60,255).status==OM_OK);CHECK(on(0,OM_GEN,1,60,255).status==OM_FULL);CALL(om_stop_storm(&m,0));CHECK(on(0,OM_GEN,1,60,255).status==OM_OK);
  CALL(om_wait(&m,1));s=on(1,OM_STORM,1,60,255);q=on(1,OM_GEN,1,60,255);CALL(om_stop_storm(&m,1));CALL(om_engine_commit(&m,1));off(s.id);CHECK(gated(1));off(q.id);CHECK(!gated(1));
 }
}
static unsigned requests(void)
{
    unsigned n=0;for(unsigned i=0;i<OM_REQUESTS;i++)n+=m.request[i].state!=OM_FREE;return n;
}
static void capacity_recovery(void)
{
    for(unsigned mode=0;mode<4;mode++){
        setup(mode,OM_LAST);om_result first={0};
        /* Sixty-four logical owners can share one acoustic group. */
        for(unsigned i=0;i<OM_REQUESTS;i++){om_result r=on(0,OM_GEN,i,60,255);CHECK(r.status==OM_OK);if(!i)first=r;}
        CHECK(requests()==64&&gated(0)==(mode==OM_UNISON?3u:1u));
        copy=m;CHECK(on(0,OM_LOCAL,500,60,255).status==OM_FULL);CHECK(m.next_request==copy.next_request);CHECK(!memcmp(m.request,copy.request,sizeof m.request));
        om_result repeated=on(0,OM_GEN,0,60,255);CHECK(repeated.status==OM_OK&&requests()==64&&repeated.id!=first.id);off(first.id);CHECK(gated(0));
        off(repeated.id);CHECK(requests()==63);CHECK(on(0,OM_LOCAL,500,60,255).status==OM_OK&&requests()==64);
        CALL(om_panic(&m,0));CHECK(!requests()&&!gated(0));CHECK(on(0,OM_GEN,1,60,255).status==OM_OK);
        /* All four independent pending queues share the same global ledger. */
        setup(mode,OM_LAST);
        for(unsigned t=0;t<4;t++){CALL(om_wait(&m,t));for(unsigned i=0;i<OM_QUEUE;i++)CHECK(on(t,OM_GEN,i,48+i,255).status==OM_OK);CHECK(on(t,OM_GEN,99,80,255).status==OM_FULL);}
        CHECK(requests()==32);for(unsigned t=0;t<4;t++){CALL(om_stop(&m,t,0));CALL(om_engine_commit(&m,t));CHECK(!gated(t));}CHECK(!requests());
        /* Idle-only mode switching is an explicit test-model restriction. */
        CHECK(on(0,OM_GEN,1,60,255).status==OM_OK);copy=m;CHECK(om_config(&m,0,(mode+1)%4,OM_LAST)==OM_BUSY);CHECK(!memcmp(&m,&copy,sizeof m));
    }
    setup(OM_UNISON,OM_LAST);om_result live=on(0,OM_LIVE,60,60,0),gen=on(0,OM_GEN,1,60,255);
    uint64_t old=m.voice[0][0].generation;CALL(om_steal(&m,0,0));CHECK(gated(0)==2);off(gen.id);CHECK(gated(0)==2);CALL(om_complete(&m,0,0,old));CHECK(gated(0)==2);off(live.id);CHECK(!gated(0));
    /* A live repeat while draining a pending-only track must not settle OFF
     * halfway through the admission transaction. */
    setup(OM_POLY,OM_LAST);CALL(om_wait(&m,0));live=on(0,OM_LIVE,60,60,0);CALL(om_disable(&m,0));gen=on(0,OM_LIVE,60,60,0);CHECK(gen.status==OM_OK&&m.track[0].gate==OM_DRAIN);off(live.id);CALL(om_engine_commit(&m,0));CHECK(gated(0));off(gen.id);finish(0);CHECK(m.track[0].gate==OM_OFF);
}
static uint32_t random32(uint32_t*x){*x^=*x<<13;*x^=*x>>17;*x^=*x<<5;return *x;}
static uint64_t run(unsigned seed)
{
    setup(seed%4,(seed/4)%3);uint64_t tickets[128]={0};unsigned cursor=0;uint32_t rng=seed+1;
    for(unsigned i=0;i<8192;i++){
        context_seed=seed;context_step=i;uint32_t x=random32(&rng);unsigned t=(x>>8)%4,ch=(x>>16)%16,p=36+(x>>12)%48;
        switch(x%14){
        case 0:case 1:case 2:case 3:{om_result r=on(t,x%4,(x>>20)%32,p,x%4==OM_LIVE?ch:255);if(r.status==OM_OK)tickets[cursor++%128]=r.id;break;}
        case 4:case 5:off(tickets[(x>>16)%128]);break;
        case 6:CALL(om_pedal(&m,ch,(x>>7)&1));break;
        case 7:CALL(om_cc123(&m,ch));break;
        case 8:CALL(om_stop(&m,t,(x>>7)&1));break;
        case 9:CALL(om_wait(&m,t));break;
        case 10:CALL(om_engine_commit(&m,t));break;
        case 11:{unsigned s=(x>>16)%OM_CAP;if(m.voice[t][s].active)CALL(om_steal(&m,t,s));break;}
        case 12:{unsigned s=(x>>16)%OM_CAP;uint64_t gen=m.voice[t][s].generation;CALL(om_complete(&m,t,s,(x&128)?gen:gen-1));break;}
        case 13:CALL(om_reset(&m,t));CHECK(om_config(&m,t,(x>>10)%4,(x>>14)%3)==OM_OK);CHECK(om_enable(&m,t,1)==OM_OK);break;
        }
    }
    uint64_t h=14695981039346656037ull;const unsigned char*p=(const unsigned char*)&m;for(unsigned i=0;i<sizeof m;i++)h=(h^p[i])*1099511628211ull;return h;
}
int main(void)
{
    CHECK(sizeof(om_request)==16&&sizeof(om_voice)==16&&sizeof(om_track)==16&&sizeof(om_model)==1656);
    overlap();for(unsigned mode=0;mode<4;mode++)permutations(mode,0,0);simultaneous_and_burst();priorities();generations();pending();controls();wire_keys();bounds();capacity_recovery();producer_scopes();
    for(unsigned seed=0;seed<32;seed++){uint64_t a=run(seed),b=run(seed);CHECK(a==b);}
    printf("ownership model: %llu checks; %llu events; max loop visits/event=%llu; audio allocations=%u\n",checks,events,max_operations,allocations);
    printf("maximum event: %s; mode=%u seed=%u step=%u (zero seed/step outside randomized replay)\n",max_expression,max_mode,max_seed,max_step);
    printf("bytes request=%zu binding=%zu track=%zu total=%zu; capacities requests=%u queued/track=%u candidates/track=%u global acoustic=%u grain/track=%u\n",sizeof(om_request),sizeof(om_voice),sizeof(om_track),sizeof(om_model),OM_REQUESTS,OM_QUEUE,OM_CANDIDATES,OM_SLOTS,OM_CAP);return 0;
}
