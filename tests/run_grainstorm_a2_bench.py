#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Matched actual full-render bridge cost vs A1; native evidence only."""
import argparse,pathlib,subprocess,json,statistics,hashlib
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='d37be71892a4a3ff7f36244d25ed688dce45533e'
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True,timeout=600);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr);return q.stdout
res={'timing':{},'inputs':{}}
owned=['-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
for name,tree in [('a1',b),('a2',r)]:
 s=(r/'tests/grainstorm_alpha_bench.c').read_text().replace('"hostsim.c"','"'+str(tree/'tests/hostsim.c')+'"')
 if name=='a2':s=s.replace(' for(unsigned b=0;b<loops;b++){',''' for(unsigned b=0;b<loops;b++){
  if(b%128==0){g2_init(&g2_ui);g2_ui.desired=ga.config;g2_ui.dirty=1;}
  g2_poll(&g2_mailbox,&g2_ui,(uint32_t)((uint64_t)b*CTL*1000/FS));''')
 f=o/(name+'.c');f.write_text(s);res['inputs'][name]=hashlib.sha256(f.read_bytes()).hexdigest()
 run(['cc','-O2','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-Ibuild/gen','-Ifirmware/src','-Itests',*owned,f,'-lm','-o',o/name],name+'-build')
for tracks in [1,4]:
 for active in [0,1]:
  pairs={'a1':[],'a2':[]}
  for rep in range(5):
   for name in (['a1','a2'] if rep%2 else ['a2','a1']):pairs[name].append(run([o/name,str(tracks),str(active)],f'{name}-{tracks}-{active}-{rep}').strip())
  assert len({tuple(v.split()[1:]) for values in pairs.values() for v in values})==1,pairs
  res['timing'][f'{tracks}/{active}']={'raw':pairs,'median_ns_frame':{n:statistics.median(float(v.split()[0].split('=')[1]) for v in values) for n,values in pairs.items()}}
res['stack_usage']={f.name:f.read_text() for f in o.glob('*.su')}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps(res['timing'],indent=2))
