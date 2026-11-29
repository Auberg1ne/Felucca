#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Qualification only: output to a new external directory; no target build/commit."""
import argparse,concurrent.futures,json,pathlib,subprocess
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--reference-tree',required=True,type=pathlib.Path);a=p.parse_args()
r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();b=a.reference_tree.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
base='355deb0e6d2f87b519002ce10bae8ab6e0c77a1b'
for n in ['input_admission.h','ownership_shadow.h','seq.c','midi_control.c','voice.c','voice_lifecycle.h','fx.c']:
 name='firmware/src/'+n;assert (b/name).read_bytes()==subprocess.check_output(['git','show',base+':'+name],cwd=r),name
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1']
legacy=['-fno-sanitize=signed-integer-overflow,shift'];gate=['-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1']
def build(n,src,flags):
 cmd=f+flags+[str(src),'-lm','-o',str(o/n)];(o/(n+'.command.json')).write_text(json.dumps(cmd))
 with (o/(n+'-build.log')).open('w') as log:subprocess.run(cmd,cwd=r,stdout=log,stderr=subprocess.STDOUT,check=True)
 return o/n
def run(exe,args=()):return subprocess.run([str(exe),*map(str,args)],cwd=r,capture_output=True,check=True)
def paired(exe,args=()):
 z=run(exe,args);q=run(exe,args);assert (z.stdout,z.stderr)==(q.stdout,q.stderr);(o/(exe.name+'.log')).write_bytes(z.stdout+z.stderr);return z.stdout
pure=build('strict','tests/owned_release_metadata_test.c',['-UFELUCCA_STAGED_INPUT']);paired(pure)
release=build('release','tests/owned_release_test.c',gate+legacy);release_result=paired(release).decode().strip()
full=build('owned','tests/owned_input_transaction_test.c',gate+legacy);owned=paired(full).decode().strip()
def case(label):
 src='tests/'+label+'.c';old=build('reference-'+label,src,legacy+[f'-DSHADOW_UI_SOURCE="{b}/tests/ui_test.c"']);new=build('candidate-'+label,src,legacy+gate)
 z=paired(old);q=paired(new)
 prefix=b'EQ ' if label=='ownership_equivalence_test' else b'PCM/state='
 za=[x for x in z.splitlines() if x.startswith(prefix)];qa=[x for x in q.splitlines() if x.startswith(prefix)];assert za==qa and za,label;return label,len(qa)
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:results=dict(pool.map(case,['ownership_shadow_test','ownership_shadow_pending_test','ownership_shadow_overlap_test','ownership_equivalence_test','staged_input_test']))
source=(r/'tests/ownership_shadow_cpu2_test.c').read_text();(o/'cpu-reference.c').write_text(source.replace('#include "hostsim.c"',f'#include "{b}/tests/hostsim.c"'))
(o/'cpu-owned.c').write_text(source.replace('host_tracks_init();','host_tracks_init();ot_enabled=or_enabled=1;'))
cpus=[build('cpu-reference',o/'cpu-reference.c',legacy+['-DFELUCCA_GRAIN_ONLY=0','-pthread']),build('cpu-disabled','tests/ownership_shadow_cpu2_test.c',legacy+gate+['-DFELUCCA_GRAIN_ONLY=0','-pthread']),build('cpu-enabled',o/'cpu-owned.c',legacy+gate+['-DFELUCCA_GRAIN_ONLY=0','-pthread'])]
count=0
for failure in range(4):
 for mask in ['1','3','5','10','12','rot','auto']:
  rows=[run(e,[failure,mask]) for e in cpus];assert len({z.stdout for z in rows})==1,(failure,mask);(o/f'cpu-{failure}-{mask}.log').write_bytes(rows[-1].stdout+rows[-1].stderr);count+=1
cpu_release=build('cpu-release','tests/owned_release_cpu2_test.c',legacy+gate+['-DFELUCCA_GRAIN_ONLY=0','-pthread'])
release_count=0
for mode in range(4):
 for failure in range(4):
  for mask in ['1','3','5','10','12','rot','auto']:
   z=run(cpu_release,[failure,mask,mode]);q=run(cpu_release,[failure,mask,mode]);assert(z.stdout,z.stderr)==(q.stdout,q.stderr);(o/f'cpu-release-{mode}-{failure}-{mask}.log').write_bytes(z.stdout+z.stderr);release_count+=1
summary={'release_cpu2_repeated_cases':release_count,'release':release_result,'owned':owned,'strict':'PASS/no arithmetic exclusions','repeated':'PASS','runtime_disabled_baseline':results,'cpu2_triplets':count}
(o/'results.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2))
