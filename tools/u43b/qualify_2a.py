#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Bounded refusal checkpoint only; never qualifies an operational lease."""
import argparse,hashlib,json,os,pathlib,subprocess
R=pathlib.Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();O=a.out.resolve()
assert not O.exists() and not O.is_relative_to(R);O.mkdir(parents=True)
res={}
def run(cmd,name,env=None):
 c=list(map(str,cmd));(O/(name+'.command.json')).write_text(json.dumps(c)+'\n')
 q=subprocess.run(c,cwd=R,capture_output=True,text=True,env=env,timeout=240)
 (O/(name+'.log')).write_text(q.stdout+q.stderr);assert q.returncode==0,(name,q.stderr[-1500:]);return q.stdout.strip()
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-fno-sanitize-recover=all','-fsanitize=address,undefined','-no-pie','-fstack-usage','-Ibuild/gen','-Ifirmware/src']
owned=['-DFELUCCA_'+s+'=1' for s in ['GRAINSTORM_ALPHA','VOICE_LIFECYCLE','OWNERSHIP_SHADOW','STAGED_INPUT','OWNED_INPUT_TEST','OWNED_RELEASE_TEST','OWNERSHIP_LIFECYCLE_TEST']]
for name,src,extra,args in [('joined','tests/u43b2a_maintenance_test.c',['-pthread','-DFELUCCA_GRAINSTORM_HOLD=1'],[]),('gate','tests/u43b_sample_gate_test.c',[],[]),('lifecycle','tests/ownership_lifecycle_test.c',[],['pure'])]:
 run(f+owned+extra+[src,'-lm','-o',O/name],'build-'+name)
 x=run([O/name]+args,name);assert x==run([O/name]+args,name+'-repeat');res[name]=x
# Reuse the committed16-history evidence instead of rerunning the old tree.
reference=json.loads((R/'docs/qualification/u43b/results.json').read_text())['pcm']
pcm=['cc','-O1','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1','-DGRANULAR_QUALITY_UI_SOURCE="'+str(R/'tests/ui_test.c')+'"','tests/granular_quality_test.c','-lm','-o',O/'pcm']
run(pcm,'build-pcm');res['pcm']={}
for amount in [0,100]:
 for kind in range(4):
  for case in [0,5]:
   dest=O/'out.pcm';key=f'{amount}/{kind}/{case}'
   output=run([O/'pcm',kind,case,dest],f'pcm-{amount}-{kind}-{case}',env={**os.environ,'GRC_VALUE':str(amount)})
   actual=[output,hashlib.sha256(dest.read_bytes()).hexdigest()];assert actual==reference[key],key;res['pcm'][key]=actual
(O/'out.pcm').unlink()
res.update(status='PASS_REFUSAL_FOUNDATION_ONLY',operationalLease=False,entireLeaseFence=False,explicitWritableBytes=3,browserWrites=False,targetRun=False)
(O/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps(res,indent=2))
