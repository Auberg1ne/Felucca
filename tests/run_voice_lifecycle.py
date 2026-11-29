#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Default-off mirror qualification; artifacts outside checkout. No commits/writes
outside --out. --baseline-tree must be an immutable archive of observer36d36fa.
Whole-render tests retain documented historical signed-overflow/shift exclusions;
new metadata tests have strict signed arithmetic sanitizers enabled.
"""
import argparse,concurrent.futures,hashlib,json,os,pathlib,subprocess
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--baseline-tree',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();b=a.baseline_tree.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
legacy=['-fno-sanitize=signed-integer-overflow,shift'];on=['-DFELUCCA_VOICE_LIFECYCLE=1']
def build(name,src,extra):
 exe=o/name
 with (o/(name+'-build.log')).open('w') as log:subprocess.run(f+extra+[src,'-lm','-o',str(exe)],cwd=r,stdout=log,stderr=subprocess.STDOUT,check=True)
 return exe
def run(exe,args=(),env=None):
 z=subprocess.run([str(exe),*map(str,args)],cwd=r,capture_output=True,check=True,env=env);return z.stdout,z.stderr
# Parent source pin: the new mirror baseline is observer commit, not dirty LFO2.
for file in ['firmware/src/voice.c','firmware/src/fx.c','firmware/src/seq.c']:
 pin=subprocess.check_output(['git','show','36d36fa65c341d1eca129ce97105b50673149530:'+file],cwd=r)
 assert (b/file).read_bytes()==pin,file
metadata=build('metadata','tests/voice_lifecycle_metadata_test.c',[]);(o/'metadata.log').write_bytes(b''.join(run(metadata)))
strict=build('strict','tests/voice_lifecycle_test.c',on);(o/'strict.log').write_bytes(b''.join(run(strict,['metadata'])))
allocator=build('allocator','tests/voice_lifecycle_test.c',on+legacy+['-DFELUCCA_VOICE_OBSERVER=1']);outputs=[run(allocator) for _ in range(2)];assert outputs[0]==outputs[1];(o/'allocator.log').write_bytes(b''.join(outputs[0]))
# Existing allocator conformance hash against parent, off, on, both facilities.
semantic=[]
for name,extra in [('parent',[f'-DOBSERVER_UI_SOURCE="{b}/tests/ui_test.c"']),('off',[]),('on',on),('both',on+['-DFELUCCA_VOICE_OBSERVER=1'])]:
 exe=build(name,'tests/voice_observer_test.c',legacy+extra);z=run(exe);(o/(name+'.log')).write_bytes(b''.join(z));semantic.append([x for x in z[0].splitlines() if x.startswith(b'state=')])
assert semantic.count(semantic[0])==4
# Same failed-job behavior with mirror off/on: not claiming failed C1 replay
# matches successful one-core PCM (legacy fallback can rerender partial work).
cpus={}
for enabled in [0,1]:cpus[enabled]=build('cpu'+str(enabled),'tests/voice_lifecycle_cpu2_test.c',legacy+['-DFELUCCA_GRAIN_ONLY=0','-pthread',f'-DFELUCCA_VOICE_LIFECYCLE={enabled}'])
count=0
for failure in range(4):
 for mask in ['1','3','5','10','12','rot','auto']:
  outputs=[run(cpus[v],[failure,mask]) for v in [0,1]];assert outputs[0][0]==outputs[1][0],(failure,mask,outputs)
  (o/f'cpu-{failure}-{mask}.log').write_bytes(b''.join(outputs[1]));count+=1
(o/'results.json').write_text(json.dumps({'strict':'PASS','allocator':'deterministic PASS','semantic':'parent/off/on/both exact','cpu2_pairs':count},indent=2)+'\n');print((o/'results.json').read_text())
