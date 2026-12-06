#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused existing gates on the isolated HOLD source; no target claims."""
import argparse,pathlib,subprocess,json,concurrent.futures,importlib.util
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-3000:]);return q.stdout
def overlay(tree,dest):
    s=(tree/'firmware/hal/fm1_cpu1.h').read_text()
    s=s.replace('#include "fm1_sys.h"', '// #include "fm1_sys.h"')
    s=s.replace('#define FM1_C1_CLK (*(volatile uint32_t *)0x00010008u)','#define FM1_C1_CLK regs[0]\n#define FM1_C1_CON regs[1]\n#define fm1_cpu1_halt halt_mock')
    s=s.replace('#define FM1_C1_T4 (*(volatile uint32_t *)0x10804u)', '#define FM1_C1_T4 ticks_mock()')
    s=s.replace('#define FM1_C1_SYNC() __asm__ volatile("csync" ::: "memory")','#define FM1_C1_SYNC() sync_mock()')
    s=s.replace('extern uint32_t _c1_ustack[], _c1_sstack_top[];', 'static uint32_t _c1_ustack[1088];\n#define _c1_sstack_top (_c1_ustack+1088)')
    for i,address in enumerate(['0x1EEF2D8u','0x1EEF2DCu','0x1EEF2E0u','0x1EEF2E4u','0x1EEF2D0u','0x01C7FFF8u'],2):
     s=s.replace('*(volatile uint32_t *)'+address, 'regs['+str(i)+']')
    s=s.replace('*(volatile uint32_t *)(0x1EEF300u + 4u * i)', 'regs[16+i]')
    s=s.replace('volatile uint32_t job, arg;', '_Atomic uint32_t job, arg;')
    s=s.replace('void (*volatile fn)(uint32_t);', '_Atomic(void (*)(uint32_t)) fn;')
    s=s.replace('volatile uint32_t check;', '_Atomic uint32_t check;')
    s=s.replace('volatile uint32_t alive, done;', '_Atomic uint32_t alive, done;')
    s=s.replace('volatile uint32_t bad, bad_job, bad_done, bad_fn;', '_Atomic uint32_t bad, bad_job, bad_done, bad_fn;')
    s=s.replace('volatile uint32_t fm1_c1_trace;', '_Atomic uint32_t fm1_c1_trace;')
    (dest/'fm1_cpu1_host.h').write_text(s)
    (dest/'fm1_t2.h').write_bytes((r/'firmware/hal/fm1_t2.h').read_bytes())

overlay(r,o)
strict=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
owned=['-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
def test(name):
 flags=['-DFELUCCA_TARGET_T2=1'] if name=='grainstorm_t2_hal' else []
 if name in ['grainstorm_t1','ownership_lifecycle']:flags=([x for x in owned if not x.startswith('-DFELUCCA_GRAINSTORM_')] if name=='grainstorm_t1' else owned)+['-fno-sanitize=signed-integer-overflow,shift']+(['-DFELUCCA_GRAINSTORM_T1=1'] if name=='grainstorm_t1' else [])
 run(strict+flags+['tests/'+name+'_test.c','-pthread','-lm','-o',o/name],name+'-build');return name,run([o/name],name)
names=['grainstorm_t2_measure','grainstorm_t2_hal','grainstorm_t2_audio','grainstorm_t3_snapshot','grainstorm_t3_capture','grainstorm_t1','ownership_lifecycle','grain_short_envelope','grain_stutter_gate','grain_filter_mod','grain_filter_transition','grain_filter_response']
res={}
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
 for n,s in pool.map(test,names):res[n]=s;print(n,s[-150:],flush=True)
res['browser']=run(['node','tests/grain_mod_browser_test.mjs'],'browser')
spec=importlib.util.spec_from_file_location('b',r/'tools/build.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);assert not m.mmio_check();res['mmio']='PASS'
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n')
