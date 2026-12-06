#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,subprocess,json,os,hashlib,argparse,wave,struct,math,sys
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def run(cmd,name,env=None,check=True):
 q=subprocess.run(list(map(str,cmd)),cwd=r,env=env,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));
 if check:assert not q.returncode,(name,q.stderr[-3000:])
 return q.stdout if check else q
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='599488606f540caab6d3605894f5c4021aeea62a'
run(['python','tools/prepare_s1_factory.py','--verify'],'masters')
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
run(f+['tests/s1_decode_test.c','-lm','-o',o/'decode'],'decode-build');res={'decode':run([o/'decode',o],'decode'),'pcm':{}}
# Inject exactly the candidate header into BOTH source trees. Source-code DSP
# comparisons must not compare deliberately different factory libraries.
for name,t in [('parent',b),('candidate',r)]:
 run(f+['-fno-sanitize=signed-integer-overflow,shift','-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1','-DGRANULAR_QUALITY_UI_SOURCE="'+str(t/'tests/ui_test.c')+'"','tests/granular_quality_test.c','-lm','-o',o/name],'build-'+name)
for src in [0,2,3,13,14]:
 for kind in range(4):
  for case in [1,3,4]:
   rows=[]
   for name in ['parent','candidate']:
    path=o/(name+'.pcm');out=run([o/name,str(kind),str(case),path],f'{name}-{src}-{kind}-{case}',env={**os.environ,'GRAIN_SOURCE':str(src),'GRC_VALUE':'100' if case==4 else '0'});record=json.loads(out);assert record['nonzero']>0 and record['peak']<=32767
    if case==1:assert record['admitted']>record['reverse_admitted']
    if case==3:assert record['reverse_admitted']>0
    rows.append((record,sha(path)))
   assert rows[0]==rows[1];res['pcm'][f'{src}/{kind}/{case}']={'record':rows[0][0],'sha256':rows[0][1]}
(o/'pcm-results.json').write_text(json.dumps(res,indent=2)+'\n')
# This historical multi-engine fixture has a known COFFEE-profile C3
# expectation mismatch. Require identical parent failure if it occurs; retain it.
for n in ['sample_delete_test','grc_persistence_test','upreset_test']:
 flags=[x for x in f if not x.startswith('-fsanitize=') and x!='-fno-sanitize-recover=all'] if n=='sample_delete_test' else f
 run(flags+[f'tests/{n}.c','-lm','-o',o/n],n+'-build')
 q=run([o/n],n,check=False)
 if q.returncode:
  run(flags+[b/f'tests/{n}.c','-lm','-o',o/(n+'-parent')],n+'-parent-build');base=run([o/(n+'-parent')],n+'-parent',check=False)
  failures=lambda t:[l for l in t.splitlines() if l.endswith('FAIL')]
  assert n=='sample_delete_test' and q.returncode==base.returncode==1 and failures(q.stdout)==failures(base.stdout)==['sample delete: C3 project restore cannot authorize quarantined engine sources FAIL']
  res[n]={'classification':'matched inherited COFFEE-profile historical expectation mismatch','exit':q.returncode,'failures':failures(q.stdout)}
 else:res[n]=q.stdout
res['browser']=run(['node','tests/s1_browser_test.mjs'],'browser-order')
res['legacy_browser']=run(['node','web/test_sample_order.mjs'],'legacy-browser-order')
res['headers']={p.name:sha(p) for p in (r/'build/gen').glob('*.h')}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('S1 decoder, 60 same-asset PCM/state pairs and strict persistence/editor gates passed; matched inherited storage fixture result recorded')
