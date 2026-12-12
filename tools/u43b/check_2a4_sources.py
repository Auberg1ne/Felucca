#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Source contracts only, NOT target disassembly or physical qualification."""
import pathlib,json,hashlib
R=pathlib.Path(__file__).resolve().parents[2]
def read(p):return (R/p).read_text()
s=read('firmware/hal/fm1_cpu1.h');a=s.index('static int fm1_cpu1_maintenance_idle');b=s.index('\n#endif',a);idle=s[a:b]
assert 'FM1_C1_SYNC();' in idle and 'fm1_c1_mb.done != j' in idle
for x in ['!fm1_c1_on','!fm1_c1_mb.alive','fm1_c1_gave_up','fm1_c1_mb.bad']:assert x in idle
assert 'fm1_cpu1_hold(' not in idle and 'fm1_cpu1_start(' not in idle
assert s.index('fn(arg);')<s.index('fm1_c1_mb.done = j;')
p=read('firmware/hal/fm1_sample_maintenance.h');a=p.index('static RAMFN int sm_xip_probe_ram');b=p.index('/* Internal FOREGROUND',a);probe=p[a:b]
for x in ['fl_enter','fl_exit','fl_prog','fl_erase','printf','memcpy']:assert x not in probe
assert 'fm1_c1_mb.job != sm_lease.job' in probe and 'fm1_c1_mb.done != sm_lease.job' in probe
assert p.index('sm_lease.window = 1')<p.index('irq_save()')<p.index('FL_FAR(sm_xip_probe_ram)()')<p.index('sm_lease.window = 0')<p.index('irq_restore(f)')
f=read('firmware/src/fx.c');assert '(!SM_C1_BLOCKED() && C1_ON())' in f
m=f[f.index('static void mix_block(int32_t *out, uint32_t n)'):];assert m.index('C1_WAIT()')<m.index('sm_lease_boundary(sm_joined,sm_suppressed)')<m.index('sm_joined_poll(sm_joined)')
acq=read('firmware/src/sample_maintenance.h');acq=acq[acq.index('static unsigned sm_lease_acquire'):acq.index('static void sm_joined_poll')];assert acq.index('C1_MAINTENANCE_IDLE(&job)')<acq.index('sm_release_clean()')
e=read('firmware/src/editor.c');assert 'static int ed_smp_maintenance_permitted(void) { return 0; }' in e
j=e[e.index('static int ed_smp_journal_write'):e.index('static int ed_smp_journal_ready')];assert '!ed_smp_maintenance_permitted()' in j
flash=read('firmware/hal/fm1_flash.h');assert 'if (dt > max_us) { *took_us = dt; return -4; }' in flash
for start,end in [('static RAMFN int fl_erase4k_ram','static RAMFN int fl_prog_ram'),('static RAMFN int fl_prog_ram','static RAMFN int fl_read_ram')]:
 body=flash[flash.index(start):flash.index(end)];assert body.index('fl_wait_ready(')<body.index('fl_exit(&s);')<body.index('return rc;')
paths=['firmware/hal/fm1_cpu1.h','firmware/hal/fm1_sample_maintenance.h','firmware/src/fx.c','firmware/src/sample_maintenance.h','firmware/hal/fm1_flash.h']
print(json.dumps({'status':'PASS_SOURCE_CONTRACTS_ONLY','norRecoveryBlocker':'ready timeout can restore XIP/return to flash without proving chip idle','targetRamLeaf':'UNQUALIFIED','physicalCpu2Idle':'UNQUALIFIED','hashes':{p:hashlib.sha256((R/p).read_bytes()).hexdigest() for p in paths}},indent=2))
