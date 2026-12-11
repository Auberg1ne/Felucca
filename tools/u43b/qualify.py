#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Qualify the closed native gate, NOT an operational maintenance lease."""
import argparse,pathlib,subprocess,json,hashlib,os
R=pathlib.Path(__file__).resolve().parents[2];p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();B=a.parent_tree.resolve();O=a.out.resolve();assert not O.exists() and not O.is_relative_to(R);O.mkdir(parents=True)
def run(cmd,name,cwd=R,env=None):
 c=list(map(str,cmd));q=subprocess.run(c,cwd=cwd,env=env,capture_output=True,text=True,timeout=240);(O/(name+'.log')).write_text(q.stdout+q.stderr);(O/(name+'-command.json')).write_text(json.dumps(c));assert q.returncode==0,(name,q.stderr[-1500:]);return q.stdout.strip()
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=B,text=True).strip()=='da8cea150593cacb5a7e7449becb43d2be0074bc'
assert subprocess.check_output(['git','-C','firmware/engines','rev-parse','HEAD'],cwd=R,text=True).strip()=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
owned=['-DFELUCCA_'+s+'=1' for s in ['GRAINSTORM_ALPHA','VOICE_LIFECYCLE','OWNERSHIP_SHADOW','STAGED_INPUT','OWNED_INPUT_TEST','OWNED_RELEASE_TEST','OWNERSHIP_LIFECYCLE_TEST']]
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-fno-sanitize-recover=all','-fsanitize=address,undefined','-no-pie','-fstack-usage','-Ibuild/gen','-Ifirmware/src'];res={}
run(f+owned+['tests/u43b_sample_gate_test.c','-lm','-o',O/'gate'],'build-gate');res['gate']=run([O/'gate'],'gate')
for name,tree in [('parent',B),('candidate',R)]:
 run(f+['tests/editor_stable_test.c','-lm','-o',O/('stable-'+name)],'build-stable-'+name,cwd=tree);res['stable-'+name]=run([O/('stable-'+name)],'stable-'+name)
 res['sections-'+name]=run(['size','-A',O/('stable-'+name)],'sections-'+name)
# Existing pointer-free PCM/state oracle, selected16 histories only. Plain audio
# builds add NO sanitizer exclusions; strict protocol/safety builds are above.
res['pcm']={}
for name,tree in [('parent',B),('candidate',R)]:
 cmd=['cc','-O1','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1','-DGRANULAR_QUALITY_UI_SOURCE="'+str(tree/'tests/ui_test.c')+'"','tests/granular_quality_test.c','-lm','-o',O/('pcm-'+name)]
 run(cmd,'build-pcm-'+name)
for amount in [0,100]:
 for kind in range(4):
  for case in [0,5]:
   pair=[]
   for name in ['parent','candidate']:
    dest=O/(name+'.pcm');out=run([O/('pcm-'+name),kind,case,dest],f'pcm-{name}-{amount}-{kind}-{case}',env={**os.environ,'GRC_VALUE':str(amount)});pair.append([out,hashlib.sha256(dest.read_bytes()).hexdigest()])
   assert pair[0]==pair[1];res['pcm'][f'{amount}/{kind}/{case}']=pair[0]
for n in ['test_physical_connection','test_physical_parameters','test_sample_laboratory','test_backup','test_grain_only','test_sample_order','test_win_persistence']:res[n]=run(['node','web/'+n+'.mjs'],n)
res['transfer-infrastructure']=run(['node','tools/u43/test_transfer.mjs'],'transfer')
res['target-help']=run(['python3','tools/u43b/target.py','--help'],'target-help')
res.update(status='PASS_CLOSED_GATE_ONLY',maintenanceLease='NOT_IMPLEMENTED',browserUpload='DISABLED',extraWritableState=0,targetQualification='NOT_RUN',inheritedC3='Parent evidence retained; candidate legacy sample-recovery setup intentionally refuses and is not classified as an identical inherited run')
(O/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps({'status':res['status'],'gate':res['gate'],'pcmPairs':len(res['pcm']),'lease':res['maintenanceLease']}))
