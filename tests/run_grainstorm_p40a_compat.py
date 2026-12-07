#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused correction gates; no target build or binary difference masking."""
import argparse,concurrent.futures,hashlib,json,pathlib,re,subprocess,sys
p=argparse.ArgumentParser();p.add_argument('--p3-tree',required=True,type=pathlib.Path);p.add_argument('--p4-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
trees={'p3':a.p3_tree.resolve(),'p4':a.p4_tree.resolve(),'correction':r};pins={'p3':'64417cf10a58612e28429541d13cd71d9ff3142f','p4':'f819bf4fe6235031ec3f95f082ffbd284c310fd0','correction':'f819bf4fe6235031ec3f95f082ffbd284c310fd0'}
for n,t in trees.items():
 if n=='correction':
  assert subprocess.run(['git','merge-base','--is-ancestor',pins[n],'HEAD'],cwd=t,capture_output=True).returncode==0
  assert (t/'firmware/src/grainstorm_counterpoint.h').read_bytes()==subprocess.check_output(['git','show',pins['p3']+':firmware/src/grainstorm_counterpoint.h'],cwd=t)
 else:assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=t,text=True).strip()==pins[n]
 assert subprocess.check_output(['git','-C','firmware/engines','rev-parse','HEAD'],cwd=t,text=True).strip()=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
 if n!='correction':assert not subprocess.check_output(['git','status','--porcelain'],cwd=t,text=True).strip()
def sha(data):return hashlib.sha256(data).hexdigest()
headers={n:{f.name:sha(f.read_bytes()) for f in (t/'build/gen').glob('*.h')} for n,t in trees.items()};assert headers['p3']==headers['p4']==headers['correction'] and headers['p3']
def run(cmd,name,tree=r):
 q=subprocess.run(list(map(str,cmd)),cwd=tree,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert q.returncode==0,(name,q.stderr[-2000:]);return q.stdout
# Reuse only the affected suites. Full audio, UI, CPU2 and NOR sweeps are excluded.
def suite(name):
 script='run_grainstorm_focus.py' if name=='focus' else 'run_grainstorm_counterpoint.py'
 run([sys.executable,'tests/'+script,'--out',o/name],name);return name,json.loads((o/name/'results.json').read_text())
res={'headers':headers['correction'],'suites':{},'compiled_out':{}}
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
 for name,value in pool.map(suite,['counterpoint','focus']):res['suites'][name]=value;print(name,'PASS',flush=True)
owned=['-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_RELEASE=1','-DFELUCCA_GRAINSTORM_COUNTERPOINT=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
for profile,flags in [('ordinary',[]),('alpha',owned),('diagnostic',owned+['-DFELUCCA_TARGET_T2=1','-DFELUCCA_TARGET_T3=1'])]:
 assembly={}
 for name,tree in trees.items():
  dest=o/(name+'-'+profile+'.s');run(['cc','-Os','-S','-w','-Wno-implicit-function-declaration','-fno-ident','-DFELUCCA_SLICE=0','-DFELUCCA_ICONS=0','-DFELUCCA_GRAINSTORM_CONDUCTOR=0','-Ifirmware/hal','-Ifirmware/src','-Ibuild/gen',*flags,'firmware/src/felucca.c','-o',dest],name+'-'+profile,tree)
  # Remove only preprocessor line comments. No code, data, date or assembler directive is masked.
  assembly[name]=re.sub(r'^# [0-9]+ .*\n','',dest.read_text(),flags=re.M)
 assert assembly['p3']==assembly['p4']==assembly['correction'],profile
 res['compiled_out'][profile]={n:sha(s.encode()) for n,s in assembly.items()};print(profile,'complete production assembly/data identity PASS',flush=True)
res['native_compiler']=subprocess.check_output(['cc','--version'],text=True).splitlines()[0];res['target']='Not rerun locally; supplied Codespaces evidence is documented separately';(o/'results.json').write_text(json.dumps(res,indent=2)+'\n')
