/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef GRAINSTORM_OWNERSHIP_MODEL_H
#define GRAINSTORM_OWNERSHIP_MODEL_H
#include <stdint.h>
/* Test-only vocabulary, NOT parameter/source IDs or persistent formats. */
enum {OM_TRACKS=4,OM_SLOTS=8,OM_CAP=3,OM_REQUESTS=64,OM_QUEUE=8,OM_CANDIDATES=8};
enum {OM_LIVE,OM_GEN,OM_ARP,OM_LOCAL,OM_STORM,OM_OWNERS};
#define OM_SEQ OM_GEN /* existing generic producer retained as SEQ; STORM is distinct */
enum {OM_POLY,OM_MONO,OM_LEGATO,OM_UNISON};
enum {OM_LAST,OM_LOW,OM_HIGH};
enum {OM_OFF,OM_OWNED,OM_DRAIN};
enum {OM_FREE,OM_HELD,OM_QUEUED};
enum {OM_UP=1,OM_LOST=2};
enum {OM_BOUND,OM_CANDIDATE,OM_PENDING,OM_SILENT};
enum {OM_OK,OM_DISABLED,OM_INVALID,OM_FULL,OM_BUSY,OM_EXHAUSTED,OM_NOT_FOUND};
typedef struct {uint64_t id;uint16_t key;uint8_t track,owner,pitch,channel,state,flags;} om_request;
typedef struct {uint64_t generation;uint8_t track,pitch,gate,active,reserved[4];} om_voice;
typedef struct {uint8_t mode,priority,gate,n,candidate[OM_CANDIDATES],muted,waiting,pad[2];} om_track;
typedef struct {
    om_request request[OM_REQUESTS];
    om_voice voice[OM_TRACKS][OM_SLOTS];
    om_track track[OM_TRACKS];uint8_t pedal[16];
    uint64_t next_request,next_generation;
    uint32_t attacks,legatos,releases,steals;
    uint64_t operations;
} om_model;
typedef struct {uint64_t id;uint32_t status,members,disposition;} om_result;
void om_init(om_model*);
int om_config(om_model*,unsigned,unsigned,unsigned);
int om_enable(om_model*,unsigned,int legacy_idle);
void om_disable(om_model*,unsigned);
om_result om_on(om_model*,unsigned,unsigned,unsigned,unsigned,unsigned);
int om_off(om_model*,uint64_t);
int om_key_up(om_model*,unsigned,unsigned,unsigned,unsigned);
void om_pedal(om_model*,unsigned,unsigned);
void om_cc123(om_model*,unsigned);
void om_stop_storm(om_model*,unsigned);
void om_stop(om_model*,unsigned,int include_arp);
void om_reset(om_model*,unsigned);
void om_panic(om_model*,unsigned);
void om_cc120(om_model*,unsigned);
void om_wait(om_model*,unsigned);
void om_engine_commit(om_model*,unsigned);
void om_steal(om_model*,unsigned,unsigned);
void om_complete(om_model*,unsigned,unsigned,uint64_t);
unsigned om_members(const om_model*,unsigned,unsigned);
int om_invariants(const om_model*);
#endif
