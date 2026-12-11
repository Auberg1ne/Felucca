#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused preparation/native safety proof. No physical commands, target build or SDK install."""
import argparse,pathlib,subprocess,json,sys,struct,hashlib
r=pathlib.Path(__file__).resolve().parents[2];p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--parent-tree',required=True,type=pathlib.Path);a=p.parse_args();o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name,expected=0):
 c=list(map(str,cmd));q=subprocess.run(c,cwd=r,capture_output=True,text=True,timeout=240);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(c));assert q.returncode==expected,(name,q.stderr[-1800:]);return q.stdout.strip()
res={}
for name,cmd in [('source',['node','tools/u41/verify_source.mjs']),('policy',['node','web/test_physical_connection.mjs']),('parameters',['node','web/test_physical_parameters.mjs']),('conversion',['node','web/test_sample_laboratory.mjs',o/'fixtures']),('transfer',['node','tools/u43/test_transfer.mjs'])]:res[name]=run(cmd,name)
sys.path.insert(0,str(r/'tools'));import sampleio as sio
f=o/'fixtures';pcm=struct.unpack('<515h',(f/'fixture.pcm').read_bytes());h,d=sio.user_slot('U43',[(pcm,60,None,None)]);assert h==(f/'fixture.hdr').read_bytes() and d==(f/'fixture.adp').read_bytes();sr,x=sio.read_any_wav(f/'source.wav');ref=sio.resample(x,sr,22050);got=json.loads((f/'resampled.json').read_text());assert len(ref)==len(got);err=max(abs(a-b) for a,b in zip(ref,got));assert err<1e-12
res['python_reference']={'status':'PASS','header':len(h),'payload':len(d),'frames':len(pcm),'resampleMaxError':err}
flags=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-fno-omit-frame-pointer','-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie','-Ibuild/gen','-Ifirmware/src']
owned=['-DFELUCCA_'+s+'=1' for s in ['GRAINSTORM_ALPHA','VOICE_LIFECYCLE','OWNERSHIP_SHADOW','STAGED_INPUT','OWNED_INPUT_TEST','OWNED_RELEASE_TEST','OWNERSHIP_LIFECYCLE_TEST']]
for name,source,extra in [('native','tests/u43_sample_safety_test.c',['-Itests/u43_xip',*owned]),('fault','tests/storage_fault_gate_test.c',[]),('storage','tests/storage_test.c',[]),('stable','tests/editor_stable_test.c',[])]:
 run(flags[:1]+extra+flags[1:]+[source,'-lm','-o',o/name],'build-'+name)
 res[name]=run([o/name,*([f/'fixture.hdr',f/'fixture.adp',f/'fixture.decoded'] if name=='native' else [])],name)
# Parent/candidate recovery fixture has one inherited assertion failure; do not hide it.
parent=a.parent_tree.resolve();assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=parent,text=True).strip()=='41f7784e63fa84d039e8e2fe84859d87132d086d'
for f0 in ['tests/sample_delete_test.c','firmware/src/editor.c','firmware/src/eng_sample.c']:
 assert (r/f0).read_bytes()==(parent/f0).read_bytes()
run(flags[:1]+['-Itests/u43_xip']+flags[1:]+['tests/u43_sample_recovery_test.c','-lm','-o',o/'recovery'],'build-recovery')
res['recovery']=run([o/'recovery'],'recovery',1)
(o/'parent-recovery.c').write_text('#include "'+str(parent/'tests/sample_delete_test.c')+'"\nstatic const uint8_t *u43_sample_base(void){return nor;}\n')
pflags=[x for x in flags if not x.startswith('-I')]
run(pflags+['-Itests/u43_xip','-I'+str(parent/'build/gen'),'-I'+str(parent/'firmware/src'),o/'parent-recovery.c','-lm','-o',o/'parent-recovery'],'build-parent-recovery')
old=run([o/'parent-recovery'],'parent-recovery',1);assert old==res['recovery'];assert old.count(' FAIL')==1
res['inherited_recovery']={'classification':'CONFIRMED_INHERITED','parentExit':1,'candidateExit':1,'identicalOutput':True,'checks':len(old.splitlines()),'failure':'C3 project restore cannot authorize quarantined engine sources','assertionsChanged':False,'sanitizerExclusions':False}
for n in ['test_backup','test_grain_only','test_sample_order','test_win_persistence']:res[n]=run(['node','web/'+n+'.mjs'],n)
# Existing isolated real-handler U4.2 gateway was strictly built from unchanged C inputs.
run(flags+['tests/grain_win_i3a_gateway.c','-lm','-o',o/'gateway'],'build-gateway')
res['u42_native']=run(['node','tools/u42/native_parameters.mjs',o/'gateway'],'u42-native')
res['production_sha256']={s:hashlib.sha256((r/s).read_bytes()).hexdigest() for s in ['web/editor.html','web/make_site.py','web/sample_laboratory.js','web/sample_laboratory_ui.js']}
res.update(status='PASS_HOST_PREPARATION_AND_SAFETY_CHARACTERIZATION',physicalUpload='BLOCKED_NATIVE_SAFETY',nativePlayback='8-slot synthetic ADPCM native decoder parity after simulated reboot',physicalPersistence='NOT_TESTED')
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps(res,indent=2))
