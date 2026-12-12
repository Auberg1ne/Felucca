#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Native fixture resource comparison against exact parent, not target sizes.
Creates a disposable linked source view under --out, not a Git worktree."""
import argparse,pathlib,subprocess,json,os
R=pathlib.Path(__file__).resolve().parents[2];P='d942d79ef5f7691fe9832774a48d3f27d1fc9a21'
allowed={'firmware/src/'+n for n in ['core.h','voice.c','usb.c','midi_control.c','seq.c','input_admission.h','input_observer.h','grainstorm_alpha.h','grainstorm_control.h','sample_maintenance.h','sample_maintenance_mailbox.h','sample_producer_fence.h','ownership_lifecycle.h','midi_uart.c']}
changed=set(subprocess.check_output(['git','diff',P,'--name-only','--','firmware'],cwd=R,text=True).splitlines());assert changed<=allowed
assert not subprocess.check_output(['git','diff',P,'--','tests/u43b_sample_gate_test.c','tests/editor_test.c','tests/hostsim.c'],cwd=R)

p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();O=a.out.resolve();assert not O.exists() and not O.is_relative_to(R);O.mkdir(parents=True)
B=O/'parent-view'
# Link unchanged files, materialize only changed production sources from Git.
for sub in ['tests','firmware/src']:
 (B/sub).mkdir(parents=True)
 for src in (R/sub).iterdir():
  if src.is_file(): (B/sub/src.name).symlink_to(src)
for sub in ['firmware/hal','firmware/engines','build']:
 (B/sub).parent.mkdir(parents=True,exist_ok=True);(B/sub).symlink_to(R/sub,target_is_directory=True)
for rel in allowed:
 q=subprocess.run(['git','show',P+':'+rel],cwd=R,capture_output=True)
 if q.returncode:continue # new header unused by parent
 dest=B/rel
 if dest.exists():dest.unlink()
 dest.write_bytes(q.stdout)

flags=['cc','-O1','-w','-Wno-implicit-function-declaration','-fstack-usage','-I'+str(R/'build/gen'),'-I'+str(R/'firmware/src')]
owned=['-DFELUCCA_'+s+'=1' for s in ['GRAINSTORM_ALPHA','VOICE_LIFECYCLE','OWNERSHIP_SHADOW','STAGED_INPUT','OWNED_INPUT_TEST','OWNED_RELEASE_TEST','OWNERSHIP_LIFECYCLE_TEST']]
results={}
for profile,extra in [('off',[]),('owned',owned)]:
 for name,tree in [('parent',B),('candidate',R)]:
  exe=O/(profile+'-'+name);cmd=flags+extra+['-ffile-prefix-map='+str(B)+'='+str(R),tree/'tests/u43b_sample_gate_test.c','-lm','-o',exe];cmd=list(map(str,cmd));(O/(exe.name+'.command.json')).write_text(json.dumps(cmd)+'\n')
  q=subprocess.run(cmd,cwd=R,capture_output=True,text=True);(O/(exe.name+'-build.log')).write_text(q.stdout+q.stderr);assert q.returncode==0
  s=subprocess.check_output(['size','-A',exe],text=True);(O/(exe.name+'-sections.log')).write_text(s)
  sections={z.split()[0]:int(z.split()[1]) for z in s.splitlines() if len(z.split())==3 and z.split()[1].isdigit()};results[exe.name]=sections
  for sec in ['.text','.rodata','.data']:
   subprocess.run(['objcopy','--dump-section',sec+'='+str(O/(exe.name+sec)),str(exe)],check=True)
 for sec in ['.text','.rodata','.data']:
  same=(O/(profile+'-parent'+sec)).read_bytes()==(O/(profile+'-candidate'+sec)).read_bytes()
  results[profile+sec+'-identical']=same
  if profile=='off': assert same,(profile,sec)
 if profile=='off':assert results['off-parent']['.bss']==results['off-candidate']['.bss']
results['owned-delta']={sec:results['owned-candidate'].get(sec,0)-results['owned-parent'].get(sec,0) for sec in ['.text','.rodata','.data','.bss','.pool']}
(O/'resources.json').write_text(json.dumps(results,indent=2)+'\n');print(json.dumps(results['owned-delta']));print('default-off .text/.rodata/.data identical; .bss size identical')
