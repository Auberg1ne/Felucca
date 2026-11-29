#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Diagnostic hooks only. Artifacts outside checkout; no changes to baseline tree.
--env-fixtures is the accepted external MOD ENV.1 evidence directory.
Run existing granular/smoothing/model runners separately for their broad gates.
"""
import argparse,concurrent.futures,hashlib,json,os,pathlib,subprocess
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--baseline-tree',required=True,type=pathlib.Path);p.add_argument('--env-fixtures',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();base=a.baseline_tree.resolve();env=a.env_fixtures.resolve();assert not o.exists();assert not o.is_relative_to(r);o.mkdir(parents=True)
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=base,text=True).strip()=='a8098663a86c91024969160e08d7f7f633edb3e6'
subprocess.run(['git','diff','--exit-code','HEAD','--','firmware','tests','web'],cwd=base,check=True)
for f in ['probe.c','audio.c','trace.csv','frozen-observations.json']:assert (env/f).exists(),f
pins=json.loads((env/'frozen-observations.json').read_text())
for f in ['probe.c','audio.c','trace.csv']:assert hashlib.sha256((env/f).read_bytes()).hexdigest()==pins[f]
s=(env/'probe.c').read_text();needle='/tmp/mod-env1/source/tests/ui_test.c';assert needle in s;s=s.replace(needle,str(r/'tests/ui_test.c'));(o/'env.c').write_text(s)
s=(env/'audio.c').read_text().replace('/tmp/mod-env1/probe.c',str(o/'env.c'));(o/'env-audio.c').write_text(s)
f=[os.environ.get('CC','cc'),'-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
def task(name):
 flags=f[:];source='tests/voice_observer_test.c';args=[]
 if name not in ['strict']:flags+=['-fno-sanitize=signed-integer-overflow,shift']
 if name in ['on','strict','cpu2','env-on','env-audio']:flags+=['-DFELUCCA_VOICE_OBSERVER=1']
 if name=='strict':args=['metadata']
 if name=='baseline':flags+=['-DOBSERVER_UI_SOURCE="'+str(base/'tests/ui_test.c')+'"']
 if name=='cpu2':source='tests/voice_observer_cpu2_test.c';flags+=['-DFELUCCA_GRAIN_ONLY=0','-pthread']
 if name in ['env-on','env-off']:source=str(o/'env.c');flags+=['-DFELUCCA_GRAIN_ONLY=0']
 if name=='env-audio':source=str(o/'env-audio.c')
 exe=o/name
 with (o/(name+'-build.log')).open('w') as log:subprocess.run(flags+[source,'-lm','-o',str(exe)],cwd=r,stdout=log,stderr=subprocess.STDOUT,check=True)
 if name=='env-audio':
  for src in [13,5]:
   for dest in [28,1,21]:
    for arm in [0,1]:
     n=f'audio-{src}-{dest}-{arm}.pcm';target=o/n;subprocess.run([str(exe),str(arm),str(dest),str(target),str(src)],cwd=r,capture_output=True,check=True);assert hashlib.sha256(target.read_bytes()).hexdigest()==pins[n],n
  return name,'12/12 PCM exact'
 outs=[]
 for k in range(2 if name=='on' else 1):
  z=subprocess.run([str(exe),*args],cwd=r,capture_output=True,check=True,env={**os.environ,'SCENE':'GRAIN'});(o/(name+str(k)+'.log')).write_bytes(z.stdout+z.stderr);outs.append(z.stdout+z.stderr)
  if name.startswith('env-'):assert z.stdout==(env/'trace.csv').read_bytes()
 assert len(set(outs))==1
 return name,'PASS'
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:res=dict(pool.map(task,['on','off','baseline','strict','cpu2','env-on','env-off','env-audio']))
def state(n):return [s for s in (o/(n+'0.log')).read_text().splitlines() if s.startswith('state=')]
assert state('on')==state('off')==state('baseline')
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps(res,indent=2));print('actual allocator PCM/state exact: baseline / gate-off / gate-on')
