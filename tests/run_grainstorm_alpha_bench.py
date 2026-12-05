#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Matched native A1 footprint and full-mixer timings; NEVER target evidence."""
import argparse,hashlib,json,pathlib,statistics,subprocess
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True,timeout=300);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr);return q.stdout
owned=['-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
f=['cc','-Os','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-Ibuild/gen','-Ifirmware/src','-Itests',*owned];res={'sections':{},'timing':{}}
res['inputs']={n:hashlib.sha256((r/n).read_bytes()).hexdigest() for n in ['firmware/src/grainstorm_alpha.h','tests/grainstorm_alpha_bench.c','tests/run_grainstorm_alpha_bench.py']}
for name in ['off','on']:
 run(f+[f'-DFELUCCA_GRAINSTORM_ALPHA={int(name=="on")}','tests/grainstorm_alpha_bench.c','-lm','-o',o/name],name+'-build');sections={}
 for line in run(['size','-A',o/name],name+'-size').splitlines():
  x=line.split()
  if len(x)>1 and x[0] in ['.text','.rodata','.data','.bss']:sections[x[0]]=int(x[1])
 res['sections'][name]=sections
for tracks in [1,4]:
 for active in [0,1]:
  samples={'off':[],'on':[]}
  for rep in range(5):
   for name in (['off','on'] if rep%2 else ['on','off']):samples[name].append(run([o/name,str(tracks),str(active)],f'{name}-{tracks}-{active}-{rep}').strip())
  for name in ['off','on']:assert len({s.split()[1] for s in samples[name]})==1
  if not active:assert samples['off'][0].split()[1]==samples['on'][0].split()[1]
  else:assert samples['off'][0].split()[1]!=samples['on'][0].split()[1] and 'accept=0 ' not in samples['on'][0]
  res['timing'][f'{tracks}/{active}']={'raw':samples,'median_ns_frame':{n:statistics.median(float(s.split()[0].split('=')[1]) for s in v) for n,v in samples.items()}}
res['delta']={n:res['sections']['on'][n]-res['sections']['off'][n] for n in res['sections']['on']}
res['stack_usage']={p.name:p.read_text() for p in o.glob('*.su')}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps({'delta':res['delta'],'timing':res['timing']},indent=2))
