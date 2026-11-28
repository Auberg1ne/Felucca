#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Standalone ownership proof and memory qualification; never builds dirty firmware.
Artifacts must live outside the repository. --regressions runs the frozen G1 gates.
"""
import argparse,hashlib,json,os,pathlib,re,subprocess,sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
BASE='51dd585e8cb3c6125e015ddc7a243208b5fa7058'
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--regressions',action='store_true');a=p.parse_args();out=a.out.resolve();assert not out.is_relative_to(ROOT),'artifacts must be outside worktree';assert not out.exists(),'use fresh output directory';out.mkdir(parents=True)
subprocess.run(['git','merge-base','--is-ancestor',BASE,'HEAD'],cwd=ROOT,check=True)
assert not subprocess.check_output(['git','diff',BASE,'HEAD','--','firmware','web','build.sh','build_coffee_grains.sh'],cwd=ROOT),'this runner qualifies only production baseline51dd585'
def fingerprints():
 result={}
 for row in subprocess.check_output(['git','status','--porcelain','-z'],cwd=ROOT).split(b'\0'):
  if row:
   name=row[3:].decode();result[name]=hashlib.sha256((ROOT/name).read_bytes()).hexdigest()
 return result
before=fingerprints();(out/'worktree-before.json').write_text(json.dumps(before,indent=2)+'\n')
cc=os.environ.get('CC','cc');common=[cc,'-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-std=c11']
sources=[str(ROOT/'tests/grainstorm_ownership_model.c'),str(ROOT/'tests/grainstorm_ownership_model_test.c')]
wrap=['-Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free']
strict=out/'strict';subprocess.run(common+['-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all']+sources+wrap+['-o',str(strict)],check=True)
outputs=[]
for n in range(3):
 r=subprocess.run([str(strict)],capture_output=True,text=True,check=True);(out/f'strict-{n}.log').write_text(r.stdout+r.stderr);outputs.append(r.stdout)
assert len(set(outputs))==1,'non-deterministic strict replay';print(outputs[0],end='',flush=True)
release=out/'optimized';subprocess.run(common+['-O2']+sources+wrap+['-o',str(release)],check=True)
r=subprocess.run([str(release)],capture_output=True,text=True,check=True);assert r.stdout==outputs[0],'optimized semantics differ';(out/'optimized.log').write_text(r.stdout)
obj=out/'model.o';subprocess.run(common+['-O2','-fstack-usage','-c',sources[0],'-o',str(obj)],check=True)
size=subprocess.check_output(['size',str(obj)],text=True);(out/'size.log').write_text(size);print(size,end='',flush=True)
# No linking/toolchain substitution: this is a freestanding x86 32-bit ABI
# geometry check, explicitly not a JieLi/FM1 target build.
header=ROOT/'tests/grainstorm_ownership_model.h'
layout=out/'layout.c';layout.write_text('#include "'+str(header)+'"\n_Static_assert(sizeof(om_request)==16,"request");\n_Static_assert(sizeof(om_voice)==16,"binding");\n_Static_assert(sizeof(om_track)==16,"track");\n_Static_assert(sizeof(om_model)==1656,"total");\nom_model measured_state;\n')
for name,extra in [('native',[]),('abi32',['-m32','-ffreestanding'])]:
 subprocess.run([cc]+extra+['-std=c11','-c',str(layout),'-o',str(out/(name+'.o'))],check=True)
 (out/(name+'-symbols.log')).write_text(subprocess.check_output(['nm','-S',str(out/(name+'.o'))],text=True))
geometry={}
for capacity in [64,128,256,2292]:
 h=out/f'model-{capacity}.h';h.write_text(header.read_text().replace('OM_REQUESTS=64',f'OM_REQUESTS={capacity}'))
 c=out/f'capacity-{capacity}.c';expected=16*capacity+632;c.write_text('#include "'+str(h)+'"\n_Static_assert(sizeof(om_model)=='+str(expected)+',"capacity geometry");\nom_model measured_state;\n')
 subprocess.run([cc,'-m32','-ffreestanding','-c',str(c),'-o',str(out/f'capacity-{capacity}.o')],check=True);geometry[capacity]=expected
# Verify alignment and member offsets as well as sizeof; this is still only
# host ABI evidence. JieLi layout/link and target stack remain separate gates.
abi = out/'alignment.c'
abi.write_text('#include "'+str(header)+'"\n#include <stddef.h>\n'
 '_Static_assert(_Alignof(om_request)==EXPECTED_ALIGN,"request align");\n'
 '_Static_assert(_Alignof(om_voice)==EXPECTED_ALIGN,"voice align");\n'
 '_Static_assert(_Alignof(om_model)==EXPECTED_ALIGN,"model align");\n'
 '_Static_assert(_Alignof(om_track)==1,"track align");\n'
 '_Static_assert(offsetof(om_model,voice)==1024,"voice offset");\n'
 '_Static_assert(offsetof(om_model,track)==1536,"track offset");\n'
 '_Static_assert(offsetof(om_model,pedal)==1600,"pedal offset");\n'
 '_Static_assert(offsetof(om_model,next_request)==1616,"ID offset");\n'
 '_Static_assert(offsetof(om_model,operations)==1648,"counter offset");\n')
for name,flags in [('native',['-DEXPECTED_ALIGN=8']),('abi32',['-m32','-ffreestanding','-DEXPECTED_ALIGN=4'])]:
 subprocess.run([cc,'-std=c11']+flags+['-c',str(abi),'-o',str(out/(name+'-alignment.o'))],check=True)
(out/'geometry.json').write_text(json.dumps(geometry,indent=2)+'\n');print('32-bit capacity bytes:',geometry,flush=True)
if a.regressions:
 with (out/'baseline-regressions.log').open('w') as log:
  subprocess.run([sys.executable,str(ROOT/'tests/run_grainstorm_g1.py'),'--out',str(out/'baseline'),'--regressions'],cwd=ROOT,stdout=log,stderr=subprocess.STDOUT,check=True)
 statuses=json.loads((out/'baseline/regressions.json').read_text())
 for name in ['midi_drift_test','grain_filter_transition_test','grain_short_envelope_test','grain_stutter_gate_test','dualcore_test_diagnostic']:
  assert statuses[name]==0,('new regression',name,statuses[name])
 assert statuses['frozen_pcm_state']=='24/24 exact and repeated'
 # A passing driver is not a claim that legacy whole-UI suites are green.
 # Freeze inherited failures so a newly failing assertion cannot be concealed.
 inherited={}
 for name,filename,count in [('ratchet_test','ratchet_test.log',5),('seq155_test','seq155_test.log',2),('motion_test','motion_test.log',30),('midi_control_test_diagnostic','midi_control_test-diagnostic.log',15)]:
  assert statuses[name]==1,(name,'inherited status changed: review evidence')
  lines=(out/'baseline'/filename).read_text()
  assert len(re.findall(r'\bFAIL\s*$',lines,re.MULTILINE))==count,(name,'inherited assertion count changed')
  inherited[name]=count
 for name,symbol in [('midi_control_test','ANALOG_PRESETS'),('dualcore_test','PM_COUNT')]:
  assert statuses[name]=={'build':1}
  assert symbol in (out/'baseline'/(name+'.build.log')).read_text()
 (out/'inherited-failures.json').write_text(json.dumps(inherited,indent=2)+'\n')
 print(json.dumps(statuses,indent=2),flush=True)
assert fingerprints()==before,'existing worktree files changed'
print('PASS: strict and optimized model replay; native/32-bit layout; existing files unchanged; no production integration',flush=True)
