/* SPDX-License-Identifier: GPL-3.0-only */
/* Independent bounded ownership model. The acoustic allocator is a test double,
 * not a copy/replacement of voice.c or an implementation of audio envelopes. */
#include "grainstorm_ownership_model.h"
#include <string.h>
#define TICK(m) ((m)->operations++)
static int eligible(const om_request*r){return r->state==OM_HELD&&!(r->flags&OM_LOST);}
static int claims(om_model*m,unsigned t,unsigned p)
{
    for(unsigned i=0;i<OM_REQUESTS;i++){TICK(m);om_request*r=&m->request[i];if(eligible(r)&&r->track==t&&r->pitch==p)return 1;}return 0;
}
unsigned om_members(const om_model*m,unsigned t,unsigned p)
{
    unsigned n=0;if(t>=OM_TRACKS)return 0;for(unsigned i=0;i<OM_SLOTS;i++)n+=m->voice[t][i].active==1&&m->voice[t][i].gate&&m->voice[t][i].pitch==p;return n;
}
static int idle(const om_model*m,unsigned t)
{
    for(unsigned i=0;i<OM_REQUESTS;i++)if(m->request[i].state&&m->request[i].track==t)return 0;
    for(unsigned i=0;i<OM_SLOTS;i++)if(m->voice[t][i].active)return 0;return 1;
}
static void settle(om_model*m,unsigned t){if(m->track[t].gate==OM_DRAIN&&idle(m,t))m->track[t].gate=OM_OFF;}
static void remove_candidate(om_model*m,unsigned t,unsigned p)
{
    om_track*s=&m->track[t];unsigned n=0;for(unsigned i=0;i<s->n;i++){TICK(m);if(s->candidate[i]!=p)s->candidate[n++]=s->candidate[i];}s->n=(uint8_t)n;
}
static void silence_group(om_model*m,unsigned t,unsigned p)
{
    for(unsigned i=0;i<OM_REQUESTS;i++){TICK(m);om_request*r=&m->request[i];if(eligible(r)&&r->track==t&&r->pitch==p)r->flags|=OM_LOST;}
    remove_candidate(m,t,p);
}
static void release_group(om_model*m,unsigned t,unsigned p)
{
    for(unsigned i=0;i<OM_SLOTS;i++){TICK(m);om_voice*v=&m->voice[t][i];if(v->active==1&&v->gate&&v->pitch==p){v->gate=0;m->releases++;}}
}
void om_steal(om_model*m,unsigned t,unsigned s)
{
    if(t>=OM_TRACKS||s>=OM_SLOTS||!m->track[t].gate)return;
    om_voice*v=&m->voice[t][s];if(!v->active)return;unsigned p=v->pitch,was=v->gate;v->gate=0;v->active=2;m->steals++;
    if(was&&!om_members(m,t,p))silence_group(m,t,p);
}
void om_complete(om_model*m,unsigned t,unsigned s,uint64_t gen)
{
    if(t>=OM_TRACKS||s>=OM_SLOTS||!m->track[t].gate)return;
    om_voice*v=&m->voice[t][s];if(!v->active||!gen||v->generation!=gen)return;
    unsigned p=v->pitch,was=v->gate;v->gate=v->active=0;
    if(was&&!om_members(m,t,p))silence_group(m,t,p);settle(m,t);
}
static int bind_one(om_model*m,unsigned t,unsigned p,int soft,int legato)
{
    if(m->next_generation==UINT64_MAX)return 0;
    unsigned active=0;int slot=-1,vt=-1,vs=-1;uint64_t oldest=UINT64_MAX;
    for(unsigned k=0;k<OM_TRACKS;k++)for(unsigned i=0;i<OM_SLOTS;i++){
        TICK(m);om_voice*v=&m->voice[k][i];active+=v->active==1;
        if(k==t&&i<OM_CAP&&(v->active!=1||!v->gate)&&slot<0)slot=(int)i;
        if(v->active==1&&v->generation<oldest){oldest=v->generation;vt=(int)k;vs=(int)i;}
    }
    if(soft&&(slot<0||(active>=OM_SLOTS&&m->voice[t][slot].active!=1)))return 0;
    if(slot<0){
        oldest=UINT64_MAX;for(unsigned i=0;i<OM_CAP;i++){TICK(m);if(m->voice[t][i].generation<oldest){oldest=m->voice[t][i].generation;slot=(int)i;}}
        om_steal(m,t,(unsigned)slot);
    }else if(active>=OM_SLOTS&&m->voice[t][slot].active!=1){if(vt<0)return 0;om_steal(m,(unsigned)vt,(unsigned)vs);}
    om_voice*v=&m->voice[t][slot];*v=(om_voice){++m->next_generation,(uint8_t)t,(uint8_t)p,1,1,{0}};
    if(legato)m->legatos++;else m->attacks++;return 1;
}
static void candidate_on(om_model*m,unsigned t,unsigned p)
{
    om_track*s=&m->track[t];remove_candidate(m,t,p);
    if(s->n==OM_CANDIDATES){unsigned old=s->candidate[0];silence_group(m,t,old);release_group(m,t,old);}
    s->candidate[s->n++]=(uint8_t)p;
}
static void sync_mono(om_model*m,unsigned t)
{
    om_track*s=&m->track[t];int selected=-1,old=-1;
    for(unsigned i=0;i<s->n;i++){
        TICK(m);unsigned p=s->candidate[i];if(!claims(m,t,p))continue;
        if(selected<0||s->priority==OM_LAST||(s->priority==OM_LOW&&p<(unsigned)selected)||(s->priority==OM_HIGH&&p>(unsigned)selected))selected=(int)p;
    }
    for(unsigned i=0;i<OM_SLOTS;i++){TICK(m);om_voice*v=&m->voice[t][i];if(v->active==1&&v->gate){old=v->pitch;break;}}
    if(old==selected)return; /* same shared MONO/LEGATO/UNISON pitch coalesces */
    if(old>=0)release_group(m,t,(unsigned)old);
    if(selected<0)return;
    unsigned members=s->mode==OM_UNISON?OM_CAP:1;
    for(unsigned i=0;i<members;i++)if(!bind_one(m,t,(unsigned)selected,i!=0,old>=0&&s->mode!=OM_MONO))break;
    if(!om_members(m,t,(unsigned)selected))silence_group(m,t,(unsigned)selected);
}
static void activate(om_model*m,om_request*r)
{
    unsigned t=r->track,p=r->pitch;
    if(m->track[t].mode!=OM_POLY){candidate_on(m,t,p);sync_mono(m,t);return;}
    for(unsigned i=0;i<OM_SLOTS;i++){
        TICK(m);om_voice*v=&m->voice[t][i];
        if(v->active==1&&v->pitch==p){v->gate=1;v->generation=++m->next_generation;m->attacks++;return;}
    }
    if(!bind_one(m,t,p,0,0))r->flags|=OM_LOST;
}
static void erase_request(om_model*m,unsigned i)
{
    unsigned t=m->request[i].track,p=m->request[i].pitch;m->request[i].state=OM_FREE;
    if(!claims(m,t,p)){remove_candidate(m,t,p);release_group(m,t,p);}
    if(m->track[t].mode!=OM_POLY)sync_mono(m,t);settle(m,t);
}
void om_init(om_model*m){memset(m,0,sizeof *m);}
int om_config(om_model*m,unsigned t,unsigned mode,unsigned priority)
{
    if(t>=OM_TRACKS||mode>OM_UNISON||priority>OM_HIGH)return OM_INVALID;
    if(!idle(m,t))return OM_BUSY;m->track[t].mode=(uint8_t)mode;m->track[t].priority=(uint8_t)priority;return OM_OK;
}
int om_enable(om_model*m,unsigned t,int legacy_idle)
{
    if(t>=OM_TRACKS)return OM_INVALID;if(!legacy_idle||!idle(m,t))return OM_BUSY;m->track[t].gate=OM_OWNED;return OM_OK;
}
om_result om_on(om_model*m,unsigned t,unsigned owner,unsigned key,unsigned pitch,unsigned channel)
{
    om_result out={0,OM_INVALID,0,0};
    if(t>=OM_TRACKS||owner>=OM_OWNERS||key>65535u||pitch>127u||(owner==OM_LIVE?channel>=16u:channel!=255u))return out;
    if(m->track[t].gate==OM_OFF||(m->track[t].gate==OM_DRAIN&&(owner==OM_GEN||owner==OM_ARP||owner==OM_STORM))){out.status=OM_DISABLED;return out;}
    if(m->track[t].muted){out.status=OM_BUSY;return out;}
    if(m->next_request==UINT64_MAX||UINT64_MAX-m->next_generation<OM_CAP){out.status=OM_EXHAUSTED;return out;}
    int old=-1,slot=-1;unsigned queued=0;
    for(unsigned i=0;i<OM_REQUESTS;i++){
        TICK(m);om_request*r=&m->request[i];if(!r->state){if(slot<0)slot=(int)i;continue;}
        if(r->owner==owner&&r->key==key&&r->channel==channel&&(owner==OM_LIVE||r->track==t))old=(int)i;
        queued+=r->track==t&&r->state==OM_QUEUED;
    }
    if(old>=0&&m->request[old].track==t&&m->request[old].state==OM_QUEUED)queued--;
    if((slot<0&&old<0)||(m->track[t].waiting&&queued==OM_QUEUE)){out.status=OM_FULL;return out;}
    unsigned target_gate=m->track[t].gate;
    if(old>=0){slot=old;erase_request(m,(unsigned)old);}
    m->track[t].gate=(uint8_t)target_gate; /* replacement is one admission transaction */
    om_request*r=&m->request[slot];*r=(om_request){++m->next_request,(uint16_t)key,(uint8_t)t,(uint8_t)owner,(uint8_t)pitch,(uint8_t)channel,(uint8_t)(m->track[t].waiting?OM_QUEUED:OM_HELD),0};
    if(r->state==OM_HELD)activate(m,r);
    out.id=r->id;out.status=OM_OK;out.members=om_members(m,t,pitch);out.disposition=r->state==OM_QUEUED?OM_PENDING:r->flags&OM_LOST?OM_SILENT:out.members?OM_BOUND:OM_CANDIDATE;return out;
}
int om_off(om_model*m,uint64_t id)
{
    if(!id)return OM_NOT_FOUND;
    for(unsigned i=0;i<OM_REQUESTS;i++){
        TICK(m);om_request*r=&m->request[i];if(!r->state||r->id!=id)continue;
        if(r->owner==OM_LIVE&&m->pedal[r->channel]){r->flags|=OM_UP;return OM_OK;}
        erase_request(m,i);return OM_OK;
    }return OM_NOT_FOUND;
}
int om_key_up(om_model*m,unsigned t,unsigned owner,unsigned key,unsigned channel)
{
    if(t>=OM_TRACKS||owner>=OM_OWNERS||key>65535u||(owner==OM_LIVE?channel>=16u:channel!=255u))return OM_INVALID;
    for(unsigned i=0;i<OM_REQUESTS;i++){
        TICK(m);om_request*r=&m->request[i];
        if(r->state&&r->owner==owner&&r->key==key&&r->channel==channel&&(owner==OM_LIVE||r->track==t))return om_off(m,r->id);
    }return OM_NOT_FOUND;
}
void om_pedal(om_model*m,unsigned ch,unsigned down)
{
    if(ch>=16)return;m->pedal[ch]=(uint8_t)(down!=0);
    if(!down)for(unsigned i=0;i<OM_REQUESTS;i++){
        TICK(m);om_request*r=&m->request[i];if(r->state&&r->owner==OM_LIVE&&r->channel==ch&&(r->flags&OM_UP))erase_request(m,i);
    }
}
void om_cc123(om_model*m,unsigned ch)
{
    if(ch>=16)return;for(unsigned i=0;i<OM_REQUESTS;i++){
        TICK(m);om_request*r=&m->request[i];if(r->state&&r->owner==OM_LIVE&&r->channel==ch)(void)om_off(m,r->id);
    }
}
void om_stop(om_model*m,unsigned t,int arp)
{
    if(t>=OM_TRACKS||!m->track[t].gate)return;
    for(unsigned i=0;i<OM_REQUESTS;i++){TICK(m);om_request*r=&m->request[i];if(r->state&&r->track==t&&(r->owner==OM_GEN||(arp&&r->owner==OM_ARP)))erase_request(m,i);}
}
void om_stop_storm(om_model*m,unsigned t)
{
    if(t>=OM_TRACKS||!m->track[t].gate)return;
    for(unsigned i=0;i<OM_REQUESTS;i++){TICK(m);om_request*r=&m->request[i];if(r->state&&r->track==t&&r->owner==OM_STORM)erase_request(m,i);}
}
static void clear_track(om_model*m,unsigned t)
{
    for(unsigned i=0;i<OM_REQUESTS;i++){TICK(m);if(m->request[i].state&&m->request[i].track==t)m->request[i].state=OM_FREE;}
    for(unsigned i=0;i<OM_SLOTS;i++){TICK(m);m->voice[t][i].active=m->voice[t][i].gate=0;}
    m->track[t].n=m->track[t].waiting=0;
}
void om_reset(om_model*m,unsigned t)
{
    if(t>=OM_TRACKS)return;clear_track(m,t);memset(&m->track[t],0,sizeof m->track[t]); /* IDs never rewind */
}
void om_panic(om_model*m,unsigned t)
{
    if(t>=OM_TRACKS||!m->track[t].gate)return;clear_track(m,t);settle(m,t);
}
void om_cc120(om_model*m,unsigned t){om_panic(m,t);}
void om_disable(om_model*m,unsigned t)
{
    if(t>=OM_TRACKS||!m->track[t].gate)return;m->track[t].gate=OM_DRAIN;om_stop(m,t,1);om_stop_storm(m,t);settle(m,t);
}
void om_wait(om_model*m,unsigned t){if(t<OM_TRACKS&&m->track[t].gate)m->track[t].waiting=1;}
void om_engine_commit(om_model*m,unsigned t)
{
    if(t>=OM_TRACKS||!m->track[t].gate)return;
    for(unsigned i=0;i<OM_SLOTS;i++){TICK(m);m->voice[t][i].gate=m->voice[t][i].active=0;}
    for(unsigned i=0;i<OM_REQUESTS;i++){TICK(m);om_request*r=&m->request[i];if(r->state==OM_HELD&&r->track==t)r->flags|=OM_LOST;}
    m->track[t].n=m->track[t].waiting=0;
    for(unsigned pass=0;pass<OM_QUEUE;pass++){
        int best=-1;for(unsigned i=0;i<OM_REQUESTS;i++){TICK(m);om_request*r=&m->request[i];if(r->state==OM_QUEUED&&r->track==t&&(best<0||r->id<m->request[best].id))best=(int)i;}
        if(best>=0){om_request*r=&m->request[best];r->state=OM_HELD;if(UINT64_MAX-m->next_generation<OM_CAP)r->flags|=OM_LOST;else activate(m,r);}
    }settle(m,t);
}
int om_invariants(const om_model*m)
{
    unsigned active=0;
    for(unsigned i=0;i<OM_REQUESTS;i++){
        const om_request*r=&m->request[i];if(!r->state)continue;
        if(!r->id||r->id>m->next_request||r->track>=OM_TRACKS||r->owner>=OM_OWNERS||r->pitch>127||r->state>OM_QUEUED||!m->track[r->track].gate)return 0;
        if(r->owner==OM_LIVE?r->channel>=16:r->channel!=255)return 0;
        for(unsigned j=0;j<i;j++)if(m->request[j].state&&m->request[j].id==r->id)return 0;
    }
    for(unsigned t=0;t<OM_TRACKS;t++){
        const om_track*s=&m->track[t];unsigned queue=0,voices=0;
        if(s->n>OM_CANDIDATES||s->mode>OM_UNISON||s->priority>OM_HIGH||s->gate>OM_DRAIN)return 0;
        for(unsigned i=0;i<OM_REQUESTS;i++)queue+=m->request[i].state==OM_QUEUED&&m->request[i].track==t;
        if(queue>OM_QUEUE)return 0;
        for(unsigned i=0;i<OM_SLOTS;i++){
            const om_voice*v=&m->voice[t][i];active+=v->active==1;voices+=v->active==1&&v->gate;
            if(v->gate&&v->active!=1)return 0;
            if(v->active&&(!v->generation||v->generation>m->next_generation||v->track!=t||v->pitch>127||v->active>2))return 0;
            if(v->gate){int found=0;for(unsigned j=0;j<OM_REQUESTS;j++){const om_request*r=&m->request[j];found|=eligible(r)&&r->track==t&&r->pitch==v->pitch;}if(!found)return 0;}
        }
        if(voices>OM_CAP||(!s->gate&&!idle(m,t)))return 0;
    }return active<=OM_SLOTS;
}
