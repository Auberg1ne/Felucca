#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Qualification of default-off input/chord observations. --baseline-tree must
be a clean archive of e7e69929 with its pinned engine and generated headers.
Only writes under a new external --out. No target-build claims. Whole-render
legacy arithmetic exclusions are explicit; new metadata has none."""
import argparse,concurrent.futures,json,pathlib,subprocess
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--baseline-tree',required=True,type=pathlib.Path);a=p.parse_args()
r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();b=a.baseline_tree.resolve()
assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
for file in ['firmware/src/voice.c','firmware/src/seq.c','firmware/src/midi_control.c','firmware/src/voice_lifecycle.h']:
 assert (b/file).read_bytes()==subprocess.check_output(['git','show','e7e69929ef93d9d46fc428ef3cc2a56b2b6279d9:'+file],cwd=r),file
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
legacy=['-fno-sanitize=signed-integer-overflow,shift'];mirror=['-DFELUCCA_VOICE_LIFECYCLE=1'];on=mirror+['-DFELUCCA_INPUT_OBSERVER=1']
def build(name,src,extra):
 exe=o/name;cmd=f+extra+[src,'-lm','-o',str(exe)]
 (o/(name+'.command.json')).write_text(json.dumps(cmd))
 with (o/(name+'-build.log')).open('w') as log:subprocess.run(cmd,cwd=r,stdout=log,stderr=subprocess.STDOUT,check=True)
 return exe
def run(exe,args=()):return subprocess.run([str(exe),*map(str,args)],cwd=r,capture_output=True,check=True)
metadata=build('metadata','tests/input_observer_metadata_test.c',[]);z=run(metadata);(o/'metadata.log').write_bytes(z.stdout+z.stderr)
settings={'parent':[f'-DINPUT_UI_SOURCE="{b}/tests/ui_test.c"'],'off':[],'mirror':mirror,'on':on,'both':on+['-DFELUCCA_VOICE_OBSERVER=1']}
def variant(item):
 n,flags=item;exe=build(n,'tests/input_observer_test.c',flags+legacy);z=run(exe);(o/(n+'.log')).write_bytes(z.stdout+z.stderr)
 if n in ['on','both']:
  again=run(exe);assert (z.stdout,z.stderr)==(again.stdout,again.stderr),n
 return n,z.stdout.decode().strip()
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:semantic=dict(pool.map(variant,settings.items()))
assert len(set(semantic.values()))==1,semantic
cpus={i:build('cpu'+str(i),'tests/input_observer_cpu2_test.c',legacy+['-DFELUCCA_GRAIN_ONLY=0','-pthread']+(on if i else mirror)) for i in [0,1]}
count=0
for failure in range(4):
 for mask in ['1','3','5','10','12','rot','auto']:
  zz=[run(cpus[i],[failure,mask]) for i in [0,1]];assert zz[0].stdout==zz[1].stdout,(failure,mask)
  (o/f'cpu-{failure}-{mask}.log').write_bytes(zz[1].stdout+zz[1].stderr);count+=1
(o/'results.json').write_text(json.dumps({'metadata':'strict PASS','real_input':'deterministic PASS','semantic':semantic,'cpu2_pairs':count},indent=2)+'\n')
print((o/'results.json').read_text())
