#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused producer qualification; no target builds or feature publication."""
import argparse,pathlib,json,subprocess,hashlib,os
R=pathlib.Path(__file__).resolve().parents[2];p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--parent-view',type=pathlib.Path);a=p.parse_args();O=a.out.resolve();assert not O.exists() and not O.is_relative_to(R);O.mkdir(parents=True)
def run(cmd,name,env=None):
 c=list(map(str,cmd));(O/(name+'.command.json')).write_text(json.dumps(c)+'\n');q=subprocess.run(c,cwd=R,capture_output=True,text=True,env=env,timeout=240);(O/(name+'.log')).write_text(q.stdout+q.stderr);assert not q.returncode,(name,q.stderr[-1500:]);return q.stdout.strip()
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-fno-sanitize-recover=all','-fsanitize=address,undefined','-no-pie','-fstack-usage','-Ibuild/gen','-Ifirmware/src']
owned=['-DFELUCCA_'+s+'=1' for s in ['GRAINSTORM_ALPHA','VOICE_LIFECYCLE','OWNERSHIP_SHADOW','STAGED_INPUT','OWNED_INPUT_TEST','OWNED_RELEASE_TEST','OWNERSHIP_LIFECYCLE_TEST']]
full=['-DFELUCCA_GRAINSTORM_'+s+'=1' for s in ['HOLD','RELEASE','COUNTERPOINT','CONDUCTOR','MOTION','CHAOS','SPACE','CONDUCTING','MEMORY','MORPH','SEQUENCE']]
res={}
for name,src,extra,args in [('lease','tests/u43b2a4_lease_test.c',full+['-pthread'],[]),('producer','tests/u43b2a3_producer_test.c',full,[]),('gate','tests/u43b_sample_gate_test.c',[],[]),('storage','tests/u43b2a2_storage_test.c',[],[]),('joined','tests/u43b2a_maintenance_test.c',['-pthread','-DFELUCCA_GRAINSTORM_HOLD=1'],[]),('ownership','tests/ownership_lifecycle_test.c',[],['pure'])]:
 run(f+owned+extra+[src,'-lm','-o',O/name],'build-'+name);x=run([O/name]+args,name);assert x==run([O/name]+args,name+'-repeat');res[name]=x
# All nonempty four-track dispatch subsets, plus rotating splits. Fixed masks
# also exercise an actual host job-counter wrap; no target cycle claim.
res['leaseSplits']={}
for mask in list(map(str,range(1,15)))+['rot']:
 x=run([O/'lease',mask],'lease-mask-'+mask);assert x==run([O/'lease',mask],'lease-mask-'+mask+'-repeat');res['leaseSplits'][mask]=x
# Existing exact pointer-free PCM/state oracle. Full compiled-in producer
# helpers remain unused; this checks outside-fence behavior, not hardware.
ref=json.loads((R/'docs/qualification/u43b/results.json').read_text())['pcm']
pcm=['cc','-O1','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1','-DGRANULAR_QUALITY_UI_SOURCE="'+str(R/'tests/ui_test.c')+'"']+owned+full+['tests/granular_quality_test.c','-lm','-o',O/'pcm']
run(pcm,'build-pcm');res['pcm']={}
for amount in [0,100]:
 for kind in range(4):
  for case in [0,5]:
   dest=O/'out.pcm';key=f'{amount}/{kind}/{case}';out=run([O/'pcm',kind,case,dest],f'pcm-{amount}-{kind}-{case}',env={**os.environ,'GRC_VALUE':str(amount)})
   actual=[out,hashlib.sha256(dest.read_bytes()).hexdigest()];assert actual==ref[key],key;res['pcm'][key]=actual
(O/'out.pcm').unlink()
if a.parent_view:
 B=a.parent_view.resolve();P='1583764289272b34797f6475d05db47f6aecdf97'
 for name in ['tests/ui_test.c','tests/granular_quality_test.c','tests/hostsim.c']+subprocess.check_output(['git','diff',P,'--name-only','--','firmware'],cwd=R,text=True).splitlines():
  q=subprocess.run(['git','show',P+':'+name],cwd=R,capture_output=True)
  if not q.returncode:assert (B/name).read_bytes()==q.stdout,name
 cmd=list(pcm);cmd[cmd.index('-DGRANULAR_QUALITY_UI_SOURCE="'+str(R/'tests/ui_test.c')+'"')]='-DGRANULAR_QUALITY_UI_SOURCE="'+str(B/'tests/ui_test.c')+'"';cmd[-1]=O/'pcm-parent'
 run(cmd,'build-pcm-parent');res['exactParent']=P
 for amount in [0,100]:
  for kind in range(4):
   for case in [0,5]:
    dest=O/'out.pcm';key=f'{amount}/{kind}/{case}';out=run([O/'pcm-parent',kind,case,dest],f'parent-pcm-{amount}-{kind}-{case}',env={**os.environ,'GRC_VALUE':str(amount)})
    assert [out,hashlib.sha256(dest.read_bytes()).hexdigest()]==res['pcm'][key],key
 dest.unlink()
res['sourceContracts']=run(['python3','tools/u43b/check_2a4_sources.py'],'source-contracts')
res.update(status='PASS_SOFTWARE_LEASE_NO_IO_WINDOW_ONLY',explicitMaintenanceBytes=21,sampleWrites=False,cpu2DispatchSuppression=True,physicalXipNorRecovery='UNQUALIFIED',targetRun=False)
(O/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps({k:v for k,v in res.items() if k!='pcm'},indent=2))
