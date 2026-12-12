/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SAMPLE_MAINTENANCE_MAILBOX_H
#define SAMPLE_MAINTENANCE_MAILBOX_H
/* No sequence counter: a result must be consumed before another request.
 * Thus wraparound, overwriting required work and stale result reuse cannot
 * occur. BUSY leaves every byte untouched. No externally usable command. */
enum {SM_EMPTY,SM_REQUEST,SM_RESULT};
enum {SM_ACQUIRE=1,SM_RELEASE,SM_PRODUCER_ACQUIRE,SM_LEASE_ACQUIRE,SM_LEASE_RECOVER};
enum {SM_JOIN_FAILED=1,SM_MUSIC_BUSY,SM_FENCE_UNAVAILABLE,SM_ALREADY_OFF,SM_STORAGE_RESERVED,SM_STORAGE_RELEASED,SM_STORAGE_BUSY,SM_STORAGE_UNCERTAIN,SM_PRODUCER_RESERVED,SM_LEASE_READY,SM_CPU2_UNAVAILABLE,SM_RESET_REQUIRED,SM_WINDOW_BUSY};
typedef struct {volatile uint8_t phase;uint8_t command,result;} sm_mailbox_t;
_Static_assert(sizeof(sm_mailbox_t)==3,"maintenance mailbox budget");
static int sm_submit(sm_mailbox_t*m,unsigned command)
{
 if((command<SM_ACQUIRE||command>SM_LEASE_RECOVER)||m->phase!=SM_EMPTY)return 0;
 m->command=(uint8_t)command;RING_PUBLISH();m->phase=SM_REQUEST;return 1;
}
static int sm_take_result(sm_mailbox_t*m,unsigned*result)
{
 if(!result||m->phase!=SM_RESULT)return 0;
 RING_PUBLISH();*result=m->result;RING_PUBLISH();m->phase=SM_EMPTY;return 1;
}
#endif
