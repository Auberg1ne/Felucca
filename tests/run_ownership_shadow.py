#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Pinned-parent shadow qualification. Only writes a new external --out.
Metadata: strict ASan/UBSan. Whole-render tests explicitly retain historical
signed-overflow/shift exclusions. No production activation or commits."""
import argparse,concurrent.futures,json,pathlib,subprocess
p=argparse.ArgumentParser();p.add_argument('--out',type=pathlib.Path,required=True);p.add_argument('--baseline-tree',type=pathlib.Path,required=True);a=p.parse_args()
r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();b=a.baseline_tree.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
base='5c07de7e50cfcce4e5336a66d167ce3b0d22d77c'
for file in ['voice.c','fx.c','seq.c','midi_control.c','voice_lifecycle.h','input_observer.h']:
 name='firmware/src/'+file;assert (b/name).read_bytes()==subprocess.check_output(['git','show',base+':'+name],cwd=r),name
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all'];legacy=['-fno-sanitize=signed-integer-overflow,shift']
mirror=['-DFELUCCA_VOICE_LIFECYCLE=1'];shadow=mirror+['-DFELUCCA_OWNERSHIP_SHADOW=1']
def build(name,source,extra):
 cmd=f+extra+[source,'-lm','-o',str(o/name)];(o/(name+'.command.json')).write_text(json.dumps(cmd))
 with (o/(name+'-build.log')).open('w') as log:subprocess.run(cmd,cwd=r,stdout=log,stderr=subprocess.STDOUT,check=True)
 return o/name
def run(exe,args=()):return subprocess.run([str(exe),*map(str,args)],cwd=r,capture_output=True,check=True)
exe=build('metadata','tests/ownership_shadow_metadata_test.c',[]);zz=[run(exe) for _ in range(2)];assert (zz[0].stdout,zz[0].stderr)==(zz[1].stdout,zz[1].stderr);(o/'metadata.log').write_bytes(zz[0].stdout+zz[0].stderr)
settings={'parent':[f'-DSHADOW_UI_SOURCE="{b}/tests/ui_test.c"'],'off':[],'mirror':mirror,'input':mirror+['-DFELUCCA_INPUT_OBSERVER=1'],'shadow':shadow,'all':shadow+['-DFELUCCA_INPUT_OBSERVER=1','-DFELUCCA_VOICE_OBSERVER=1']}
def task(item):
 n,extra=item;exe=build(n,'tests/ownership_shadow_test.c',legacy+extra);z=run(exe);(o/(n+'.log')).write_bytes(z.stdout+z.stderr)
 if n in ['shadow','all']:
  zz=run(exe);assert (z.stdout,z.stderr)==(zz.stdout,zz.stderr),n
 return n,[x.decode() for x in z.stdout.splitlines() if x.startswith(b'PCM/state=')]
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:semantic=dict(pool.map(task,settings.items()))
assert len({tuple(v) for v in semantic.values()})==1,semantic
overlap={}
for n in ['parent','off','shadow']:
 exe=build('overlap-'+n,'tests/ownership_shadow_overlap_test.c',legacy+settings[n]);z=run(exe)
 (o/('overlap-'+n+'.log')).write_bytes(z.stdout+z.stderr);overlap[n]=z.stdout.decode().strip()
assert len(set(overlap.values()))==1
pending={}
for n in ['parent','off','shadow']:
 exe=build('pending-'+n,'tests/ownership_shadow_pending_test.c',legacy+settings[n]);z=run(exe)
 (o/('pending-'+n+'.log')).write_bytes(z.stdout+z.stderr);pending[n]=z.stdout.decode().strip()
assert len(set(pending.values()))==1
cpus={i:build('cpu'+str(i),'tests/ownership_shadow_cpu2_test.c',legacy+['-DFELUCCA_GRAIN_ONLY=0','-pthread']+(shadow if i else mirror)) for i in [0,1]};count=0
for failure in range(4):
 for mask in ['1','3','5','10','12','rot','auto']:
  zz=[run(cpus[i],[failure,mask]) for i in [0,1]];assert zz[0].stdout==zz[1].stdout,(failure,mask)
  (o/f'cpu-{failure}-{mask}.log').write_bytes(zz[1].stdout+zz[1].stderr);count+=1
(o/'results.json').write_text(json.dumps({'strict_metadata':'PASS/repeated','actual_paths':'PASS/deterministic','semantic':semantic,'overlap':overlap,'pending':pending,'cpu2_pairs':count},indent=2)+'\n');print((o/'results.json').read_text())
