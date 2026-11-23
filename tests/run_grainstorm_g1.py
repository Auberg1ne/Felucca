#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""G1 proof against immutable Git baseline, never the interrupted working tree.
All generated/instrumented firmware copies, binaries and traces stay in --out.
Observer/no-observer comparison checks that test instrumentation is non-invasive.
"""
import argparse,hashlib,io,json,os,pathlib,subprocess,tarfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
BASE='aeddb4b48a6be2c06f1bc37e7e7c0a85cf0c0627'
p=argparse.ArgumentParser();p.add_argument('--out',type=pathlib.Path,required=True);p.add_argument('--regressions',action='store_true');a=p.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
# No checkout/stash/reset or changes to the index/worktree. Require clean staging.
assert not subprocess.check_output(['git','diff','--cached','--name-only'],cwd=ROOT).strip(),'index must be empty'
subprocess.run(['git','merge-base','--is-ancestor',BASE,'HEAD'],cwd=ROOT,check=True)
snapshot=out/'baseline'
assert not snapshot.exists(),'choose a fresh output directory'
snapshot.mkdir();archive=subprocess.check_output(['git','archive',BASE],cwd=ROOT)
with tarfile.open(fileobj=io.BytesIO(archive)) as t:t.extractall(snapshot,filter='data')
engine_oid=subprocess.check_output(['git','rev-parse',BASE+':firmware/engines'],cwd=ROOT,text=True).strip()
engine_archive=subprocess.check_output(['git','archive',engine_oid],cwd=ROOT/'firmware/engines')
engine_dir=snapshot/'firmware/engines';engine_dir.mkdir(exist_ok=True)
with tarfile.open(fileobj=io.BytesIO(engine_archive)) as t:t.extractall(engine_dir,filter='data')
pins=json.loads((snapshot/'tests/fixtures/granular-quality.json').read_text())['inputs']
for name,digest in pins.items():
 if name.startswith('build/gen/'):
  assert hashlib.sha256((ROOT/name).read_bytes()).hexdigest()==digest, 'generated input mismatch: '+name
(out/'dependencies.json').write_text(json.dumps({'baseline':BASE,'engines':engine_oid,'generated':{str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in (ROOT/'build/gen').glob('felucca_*.h')}},indent=2)+'\n')
(snapshot/'build').mkdir(exist_ok=True);(snapshot/'build'/'gen').symlink_to(ROOT/'build'/'gen',target_is_directory=True)
# Source hashes document the exact corpus before test-only observers are applied.
manifest={str(f.relative_to(snapshot)):hashlib.sha256(f.read_bytes()).hexdigest() for f in (snapshot/'firmware'/'src').glob('*') if f.is_file()}
(out/'baseline-source-sha256.json').write_text(json.dumps(manifest,indent=2)+'\n')
cc=os.environ.get('CC','cc');flags=[cc,'-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I'+str(snapshot/'build/gen'),'-I'+str(snapshot/'firmware/src'),'-I'+str(ROOT/'tests')]
wrap=['-Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free']
def run(cmd,log):
 with (out/log).open('w') as f:r=subprocess.run(cmd,cwd=snapshot,stdout=f,stderr=subprocess.STDOUT)
 print(log,':',r.returncode,flush=True);return r.returncode
# uninstrumented reference compiled first from byte-for-byte committed firmware
source=str(ROOT/'tests/grainstorm_g1_test.c');ui='-DG1_UI_SOURCE="'+str(snapshot/'tests/ui_test.c')+'"'
subprocess.run(flags+[ui,source,'-lm',*wrap,'-o',str(out/'reference')],cwd=snapshot,check=True)
assert run([str(out/'reference'),'--state'],'reference.log')==0
seq=snapshot/'firmware/src/seq.c';original=seq.read_text();observed=original.replace('trk_note_on(', 'g1_note_on(').replace('trk_note_off(', 'g1_note_off(')
seq.write_text('#include "'+str(ROOT/'tests/grainstorm_g1_trace.h')+'"\n'+observed)
grain=snapshot/'firmware/src/eng_grain.c';gs=grain.read_text();needle='static inline int32_t gr_dec(const smp_zone_t *z, uint32_t pos, int32_t *pred, int32_t *idx)\n{';assert gs.count(needle)==1;grain.write_text(gs.replace(needle,needle+'\n    g1_decodes++;'))
subprocess.run(flags+[ui,source,'-lm',*wrap,'-o',str(out/'observed')],cwd=snapshot,check=True)
assert run([str(out/'observed'),'--state'],'observed-state.log')==0
assert (out/'reference.log').read_bytes()==(out/'observed-state.log').read_bytes()==b'state=95f05fb2ae1195fb rng=2cc55555 decodes=0 allocations=0\n','baseline digest mismatch or observer changes firmware state'
assert run([str(out/'observed')],'g1.log')==0
print((out/'g1.log').read_text(),flush=True)
# Restore ONLY the disposable baseline copy, not the user's working tree.
seq.write_text(original);grain.write_text(gs)
results={}
if a.regressions:
 for name in ['ratchet_test','seq155_test','midi_drift_test','motion_test','midi_control_test','grain_filter_transition_test','grain_short_envelope_test','grain_stutter_gate_test','dualcore_test']:
  path=snapshot/'tests'/(name+'.c')
  if not path.exists():results[name]='not present';continue
  binary=out/name
  # Existing UI/mixer suites have unrelated historical signed arithmetic; keep
  # strict new G1/filter/kernel tests separate from those inherited exclusions.
  extra=[] if name in ['grain_filter_transition_test','grain_short_envelope_test','grain_stutter_gate_test'] else ['-fno-sanitize=signed-integer-overflow,shift']
  if name=='dualcore_test':extra+=['-pthread']
  build=run(flags+extra+[str(path),'-lm','-o',str(binary)],name+'.build.log')
  if name=='dualcore_test':os.environ['SCENE']='GRAIN'
  results[name]=run([str(binary)],name+'.log') if not build else {'build':build}
  if name=='dualcore_test':del os.environ['SCENE']
  if name in ['midi_control_test','dualcore_test'] and build:
   diagnostic=out/(name+'-diagnostic')
   db=run(flags+extra+['-DFELUCCA_GRAIN_ONLY=0',str(path),'-lm','-o',str(diagnostic)],name+'-diagnostic.build.log')
   if name=='dualcore_test':os.environ['SCENE']='GRAIN'
   results[name+'_diagnostic']=run([str(diagnostic)],name+'-diagnostic.log') if not db else {'build':db}
   if name=='dualcore_test':del os.environ['SCENE']
 pcm=out/'pcm-baseline'
 pb=run(flags+['-fno-sanitize=signed-integer-overflow,shift','-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1',str(snapshot/'tests/granular_quality_test.c'),'-lm','-o',str(pcm)],'pcm.build.log')
 if pb:results['pcm']={'build':pb}
 else:
  expected=json.loads((snapshot/'tests/fixtures/granular-quality.json').read_text())['cases']
  for key,patch in json.loads((snapshot/'tests/fixtures/granular-quality-stutter.json').read_text())['audio'].items():expected[key].update(patch)
  captures={}
  for typ,name in enumerate(['CLOUD','FREEZE','STUTTER','SHIMMER']):
   for case,mode in enumerate(['low-density','high-density','minimum-size','reverse','mod-filter','four-track']):
    values=[]
    for repeat in range(2):
     path=out/(name+'-'+mode+'.pcm');r=subprocess.run([str(pcm),str(typ),str(case),str(path)],cwd=snapshot,capture_output=True,text=True,check=True)
     values.append({**json.loads(r.stdout),'pcm_sha256':hashlib.sha256(path.read_bytes()).hexdigest()})
    assert values[0]==values[1]==expected[name+'/'+mode],(name,mode,'frozen PCM/state mismatch')
    captures[name+'/'+mode]=values[0]
  (out/'pcm-frozen-results.json').write_text(json.dumps(captures,indent=2)+'\n');results['frozen_pcm_state']='24/24 exact and repeated'
 (out/'regressions.json').write_text(json.dumps(results,indent=2)+'\n')
 print(json.dumps(results,indent=2),flush=True)
assert manifest=={str(f.relative_to(snapshot)):hashlib.sha256(f.read_bytes()).hexdigest() for f in (snapshot/'firmware'/'src').glob('*') if f.is_file()},'baseline corpus changed'
print('Baseline',BASE,'unchanged; observers match original runtime trace digest; no target build',flush=True)
