#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Controlled lifecycle qualification; never builds target firmware or commits."""
import argparse,pathlib,subprocess,json,concurrent.futures
p=argparse.ArgumentParser();p.add_argument('--out',type=pathlib.Path,required=True);p.add_argument('--reference-tree',type=pathlib.Path,required=True);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();b=a.reference_tree.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
base='af462cb6ff338b364dab4137bc86d5ea0e6f5693'
for n in ['ownership_shadow.h','owned_release.h','seq.c','fx.c','voice.c','midi_control.c','input_admission.h']:
 name='firmware/src/'+n;assert (b/name).read_bytes()==subprocess.check_output(['git','show',base+':'+name],cwd=r)
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-fsanitize=address,undefined','-fno-sanitize-recover=all'];legacy=['-fno-sanitize=signed-integer-overflow,shift'];life=['-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
def build(name,src,flags):
 cmd=f+flags+[str(src),'-lm','-o',str(o/name)];(o/(name+'.command.json')).write_text(json.dumps(cmd))
 with (o/(name+'-build.log')).open('w') as log:subprocess.run(cmd,cwd=r,stdout=log,stderr=subprocess.STDOUT,check=True)
 return o/name
def run(exe,args=()):return subprocess.run([str(exe),*map(str,args)],cwd=r,capture_output=True,check=True)
def repeat(exe,args=()):
 x=run(exe,args);y=run(exe,args);assert(x.stdout,x.stderr)==(y.stdout,y.stderr);return x
strict=build('strict','tests/ownership_lifecycle_test.c',life);z=repeat(strict,['pure']);(o/'strict.log').write_bytes(z.stdout+z.stderr)
exe=build('lifecycle','tests/ownership_lifecycle_test.c',life+legacy);z=repeat(exe);(o/'lifecycle.log').write_bytes(z.stdout+z.stderr)
for label,kind in [('rejected',0),('tail',1)]:
 x=repeat(exe,[kind,0]);y=repeat(exe,[kind,1]);assert(x.stdout,x.stderr)==(y.stdout,y.stderr);(o/(label+'.log')).write_bytes(y.stdout+y.stderr)
results={}
for label,flags in [('parent',[f'-DSHADOW_UI_SOURCE="{b}/tests/ui_test.c"']),('off',[]),('unused',life)]:
 e=build('legacy-'+label,'tests/ownership_lifecycle_legacy_test.c',legacy+flags);z=repeat(e);(o/('legacy-'+label+'.log')).write_bytes(z.stdout+z.stderr);results[label]=z.stdout.decode().strip()
assert len(set(results.values()))==1
cpu=build('cpu','tests/ownership_lifecycle_cpu2_test.c',life+legacy+['-DFELUCCA_GRAIN_ONLY=0','-pthread']);count=0
for mode in range(4):
 for failure in range(4):
  for mask in ['1','3','5','10','12','rot','auto']:
   z=repeat(cpu,[failure,mask,mode]);(o/f'cpu-{mode}-{failure}-{mask}.log').write_bytes(z.stdout+z.stderr);count+=1
summary={'lifecycle':(o/'lifecycle.log').read_text().strip(),'strict':(o/'strict.log').read_text().strip(),'rejected':(o/'rejected.log').read_text().strip(),'tail':(o/'tail.log').read_text().strip(),'legacy':results,'cpu2_repeated_cases':count};(o/'results.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2))
