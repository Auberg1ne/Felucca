#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""PB-M1 exact-parent host qualification. Outputs outside all source trees.
No target claims, Git mutations, fixture regeneration or hardware operations.
T1/T2/T3 and matrix gates are separate documented invocations.
"""
import argparse,hashlib,importlib.util,json,os,pathlib,re,subprocess,time
p=argparse.ArgumentParser();p.add_argument('--parent-tree',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True)
a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve()
parent='4be47769fd22caf2b28d8a9fec47fe24d1710539'
def git(*args,cwd=b):return subprocess.check_output(['git',*args],cwd=cwd,text=True).strip()
assert git('rev-parse','HEAD')==parent and not git('status','--porcelain')
assert git('rev-parse','HEAD',cwd=r/'firmware/engines')=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
assert (r/'firmware/src/eng_grain.c').read_bytes()==(b/'firmware/src/eng_grain.c').read_bytes(),'PB-O1 excluded'
assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def run(cmd,name,cwd=r,env=None):
 q=subprocess.run(list(map(str,cmd)),cwd=cwd,env=env,capture_output=True,text=True,timeout=900)
 (o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))))
 assert q.returncode==0,(name,q.returncode,q.stderr[-2000:]);return q.stdout
res={'parent':parent,'engine':git('rev-parse','HEAD',cwd=r/'firmware/engines'),'compiler':run(['cc','--version'],'compiler').splitlines()[0]}
inputs=[*sorted((r/'firmware').glob('hal/fm1_pbm1.h')),*[r/n for n in subprocess.check_output(['git','diff','--name-only'],cwd=r,text=True).splitlines()],*sorted((r/'tests').glob('pbm1*')),pathlib.Path(__file__).resolve()]
res['inputs']={str(f.relative_to(r)):sha(f) for f in inputs}
strict=['cc','-O1','-g','-Wall','-Wextra','-Werror','-Wno-unused-variable','-Wno-unused-function','-fsanitize=address,undefined','-fno-sanitize-recover=all']
common=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all']
gate=['-DFELUCCA_TARGET_T2=1','-DFELUCCA_PB_M1=1','-include',str(r/'tests/pbm1_host_clock.h')]
run(strict+['tests/pbm1_measure_test.c','-o',o/'measure'],'measure-build');res['helpers']=run([o/'measure'],'measure');assert run([o/'measure'],'measure-replay')==res['helpers']
# Actual HAL overlay: only existing MMIO/clock/halt/barrier substitutions. Tests
# execute production C1 loop and C0 run/wait, including wrap, timeout and bad job.
spec=importlib.util.spec_from_file_location('t2',r/'tests/run_grainstorm_t2.py')
# Reuse overlay function without invoking the argument-parsing runner.
s=(r/'tests/run_grainstorm_t2.py').read_text();fn=s[s.index('def overlay('):s.index('\nt1=json.loads')];ns={'r':r};exec(fn,ns)
d=o/'hal';d.mkdir();ns['overlay'](r,d)
(d/'fm1_pbm1.h').write_bytes((r/'firmware/hal/fm1_pbm1.h').read_bytes())
s=(r/'tests/grainstorm_t2_hal_test.c').read_text().replace('#include "fm1_cpu1_host.h"','#define PBM_TICKS() ticks_mock()\n#include "fm1_cpu1_host.h"')
s=s.replace('(void)arg;atomic_fetch_add(&job_calls,1);','for(unsigned i=0;i<4;i++)if(arg>>i&1){pbm_stamp_t s=pbm_begin(1);pbm_track_end(1,i,s);}\n    atomic_fetch_add(&job_calls,1);')
s=s.replace('32<<8','(32<<8)|5')
s=s.replace('assert(fm1_t2_c1_last.job==fm1_c1_mb.job);','assert(fm1_t2_c1_last.job==fm1_c1_mb.job);\n        assert(pbm_profile.c1_valid&&pbm_profile.stage[PBM_JOB].count==i+1);')
s=s.replace('assert(!fm1_t2.receipt_valid);','assert(!fm1_t2.receipt_valid);assert(!pbm_profile.c1_valid&&pbm_profile.stage[PBM_JOB].count==80);')
(o/'hal.c').write_text(s)
run(strict+['-DFELUCCA_TARGET_T2=1','-DFELUCCA_PB_M1=1','-I'+str(d),'-pthread',o/'hal.c','-o',o/'hal-test'],'hal-build')
res['hal']=[run([o/'hal-test'],f'hal-{i}') for i in range(5)];assert len(set(res['hal']))==1
# Actual IRQ: pending shed request cannot increment actual-shed count.
s=(r/'tests/grainstorm_t2_audio_test.c').read_text().replace('#include "../firmware/hal/fm1_t2.h"','#include "'+str(r/'firmware/hal/fm1_t2.h')+'"')
s=s.replace('#include T2_AUDIO_SOURCE','#define PBM_TICKS() fm1_ticks()\n#include "'+str(r/'firmware/hal/fm1_pbm1.h')+'"\n#include T2_AUDIO_SOURCE')
s=s.replace('assert(shed_req && !shed_count);','assert(shed_req && !shed_count);assert(!pbm_profile.shed);').replace('assert(shed_count==1 && killed==1 && !trk[0].v[1].active);','assert(shed_count==1 && killed==1 && !trk[0].v[1].active);assert(pbm_profile.shed==1);')
(o/'audio.c').write_text(s)
run(strict+['-DFELUCCA_TARGET_T2=1','-DFELUCCA_PB_M1=1','-DT2_AUDIO_SOURCE="'+str(r/'firmware/src/audio.c')+'"',o/'audio.c','-o',o/'audio'],'audio-build');res['actual_shed']=run([o/'audio'],'audio')
# Real mixed C0/C1 renderer: scheduler split/cost hash + PCM/RNG/grain signature.
for name,flags in [('off',[]),('on',gate)]:run(common+flags+['tests/pbm1_mixer_test.c','-pthread','-lm','-o',o/('mixer-'+name)],'mixer-build-'+name)
res['mixer']={}
for failure in range(3):
 for mask in ['auto','rot','0','1','5','10','14','15']:
  v=[run([o/('mixer-'+n),str(failure),mask],f'mixer-{n}-{failure}-{mask}') for n in ['off','on']];assert v[0]==v[1],(failure,mask,v)
  res['mixer'][f'{failure}/{mask}']=v[0]
# Full exact-parent 96 PCM + explicit RNG/admission/load/grain/decoder hashes,
# plus live effect changes and modulation/filter crossings in all personalities.
for name,tree,flags in [('parent',b,[]),('on',r,gate)]:
 run(common+flags+['-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1','-DGRANULAR_QUALITY_UI_SOURCE="'+str(tree/'tests/ui_test.c')+'"','tests/granular_quality_test.c','-lm','-o',o/('pcm-'+name)],'pcm-build-'+name)
res['pcm_pairs']={}
for amount in [0,25,50,100,'live']:
 for kind in range(4):
  for case in range(6):
   env={**os.environ,'GRC_VALUE':str(amount if amount!='live' else 0)}
   if amount=='live':env['GRC_LIVE']='chaos'
   pair=[]
   for name in ['parent','on']:
    path=o/(name+'.pcm');q=run([o/('pcm-'+name),str(kind),str(case),path],f'pcm-{name}-{amount}-{kind}-{case}',env=env);pair.append((q,sha(path)))
   assert pair[0]==pair[1],(amount,kind,case)
   res['pcm_pairs'][f'{amount}/{kind}/{case}']={'record':json.loads(pair[0][0]),'sha256':pair[0][1]}
# T3 publication stress uses the enlarged production packet. No new transport.
s=(r/'tests/grainstorm_t3_snapshot_test.c').read_text().replace('"../firmware/hal/fm1_t3.h"','"'+str(r/'firmware/hal/fm1_t3.h')+'"').replace('"../firmware/src/grainstorm_t3_format.h"','"'+str(r/'firmware/src/grainstorm_t3_format.h')+'"')
s=s.replace('p->failures=n^0x1234;', 'for(unsigned c=0;c<2;c++)for(unsigned t=0;t<4;t++)p->profile.track[c][t]=(pbm_metric_t){n+c+t,n*3,n*7,n*11};\n        p->profile.shed=n*17;\n        p->failures=n^0x1234;')
s=s.replace('assert(v.packet.failures==', 'assert(v.packet.profile.shed==n*17);for(unsigned c=0;c<2;c++)for(unsigned t=0;t<4;t++){pbm_metric_t *m=&v.packet.profile.track[c][t];assert(m->max==n+c+t&&m->total==n*3&&m->count==n*7&&m->nested==n*11);}\n            assert(v.packet.failures==').replace('page<3','page<5')
(o/'snapshot.c').write_text(s)
run(strict+gate+['-pthread',o/'snapshot.c','-o',o/'snapshot'],'snapshot-build');res['snapshot']=run([o/'snapshot'],'snapshot')
s=(r/'tests/grainstorm_t3_capture_test.c').read_text().replace('"../firmware/hal/fm1_t3.h"','"'+str(r/'firmware/hal/fm1_t3.h')+'"').replace('"../firmware/src/grainstorm_t3.c"','"'+str(r/'firmware/src/grainstorm_t3.c')+'"')
s=s.replace('fm1_t3_capture(now+1);','pbm_profile.shed=n;pbm_profile.track[1][3].count=n*5;fm1_t3_capture(now+1);')
s=s.replace('assert(fm1_t3_view.available', 'assert(fm1_t3_view.packet.profile.shed==n&&fm1_t3_view.packet.profile.track[1][3].count==n*5);\n        assert(fm1_t3_view.available')
(o/'capture.c').write_text(s);run(strict+gate+[o/'capture.c','-o',o/'capture'],'capture-build');res['capture']=run([o/'capture'],'capture')
s=(r/'tests/grainstorm_t3_ui_test.c').read_text().replace('"../firmware/hal/fm1_t3.h"','"'+str(r/'firmware/hal/fm1_t3.h')+'"').replace('page<3','page<5')
s=s.replace('memset(&fm1_t3_view,0,sizeof fm1_t3_view);', 'memset(&fm1_t3_view,0,sizeof fm1_t3_view);{char l[24],v[24];fm1_t3_view.available=1;fm1_t3_view.packet.profile.stage[PBM_WAIT]=(pbm_metric_t){99,99,1,0};fm1_t3_view.packet.profile.stage[PBM_JOB]=(pbm_metric_t){77,77,1,0};t3_line(&fm1_t3_view,0,4,3+PBM_WAIT,l,v);assert(!strcmp(l,"WAIT")&&!strcmp(v,"99"));t3_line(&fm1_t3_view,0,4,3+PBM_JOB,l,v);assert(!strcmp(l,"C1 JOB")&&!strcmp(v,"77"));}memset(&fm1_t3_view,0,sizeof fm1_t3_view);')
(o/'ui.c').write_text(s);run(common+gate+['-DFELUCCA_TARGET_T3=1',o/'ui.c','-lm','-o',o/'ui'],'ui-build');res['ui']=run([o/'ui'],'ui')
# Architecture validator and full default-off TU assembly identity. Strip only
# inline-asm source-line comments (not instructions or data).
spec=importlib.util.spec_from_file_location('builder',r/'tools/build.py');builder=importlib.util.module_from_spec(spec);spec.loader.exec_module(builder);assert not builder.mmio_check();res['mmio']='PASS'
assembly=[]
for name,tree in [('parent',b),('off',r),('on',r)]:
 flags=['-DFELUCCA_TARGET_T2=1','-DFELUCCA_TARGET_T3=1','-DFELUCCA_PB_M1=1'] if name=='on' else []
 run(['cc','-Os','-S','-w','-Wno-implicit-function-declaration','-fno-ident','-DFELUCCA_SLICE=0','-DFELUCCA_ICONS=0','-Ifirmware/hal','-Ifirmware/src','-Ibuild/gen',*flags,'firmware/src/felucca.c','-o',o/(name+'.s')],'assembly-'+name,cwd=tree)
 clean=re.sub(r'^# [0-9]+ .*\n','',(o/(name+'.s')).read_text(),flags=re.M);assembly.append(clean)
assert assembly[0]==assembly[1];res['default_off_tu_assembly']='IDENTICAL'
# Matched native full UI/mixer linked sections: parent vs default off vs PB on.
res['native_sections']={}
for name,tree,flags in [('parent',b,[]),('off',r,[]),('t3',r,['-DFELUCCA_TARGET_T2=1']),('on',r,gate)]:
 run(['cc','-Os','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-Ibuild/gen','-Ifirmware/src','-Itests',*flags,'-DT3_UI_SOURCE="'+str(tree/'tests/ui_test.c')+'"','-DFELUCCA_TARGET_T3='+('1' if name in ['t3','on'] else '0'),'tests/grainstorm_t3_ui_test.c','-lm','-o',o/('native-'+name)],'native-build-'+name)
 sections={};blobs={}
 for line in run(['size','-A',o/('native-'+name)],'size-'+name).splitlines():
  v=line.split()
  if len(v)>1 and v[0] in ['.text','.rodata','.data','.bss']:sections[v[0]]=int(v[1])
 for sec in ['.text','.rodata','.data']:
  path=o/(name+sec);run(['objcopy','-O','binary','--only-section='+sec,o/('native-'+name),path],'objcopy-'+name+sec);blobs[sec]=sha(path)
 res['native_sections'][name]={'sizes':sections,'blobs':blobs}
assert res['native_sections']['parent']==res['native_sections']['off'];res['default_off_sections']='IDENTICAL'
# Matched native full-render overhead with actual monotonic timestamp reads.
# Parent vs PB off identity is separate; T3 vs PB+T3 measures only PB growth.
bench=['cc','-O2','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-Ibuild/gen','-Ifirmware/src','-Itests']
for name,flags in [('off',[]),('on',['-DFELUCCA_TARGET_T2=1','-DFELUCCA_PB_M1=1','-DPBM_BENCH_CLOCK=1','-include',str(r/'tests/pbm1_host_clock.h')])]:
 run(bench+flags+['tests/grain_sparkle_bench.c','-lm','-o',o/('bench-'+name)],'bench-build-'+name)
res['native_timing']={}
for tracks in [1,4]:
 for kind in range(4):
  pairs={}
  for name in ['off','on']:
   pairs[name]=[run([o/('bench-'+name),'100',str(tracks),str(kind)],f'bench-{name}-{tracks}-{kind}-{i}').split() for i in range(3)]
   assert len({tuple(v[1:]) for v in pairs[name]})==1
  assert pairs['off'][0][1:]==pairs['on'][0][1:]
  res['native_timing'][f'{tracks}/{kind}']=pairs
# Enabled ownership caller must retain all four-mode/fallback signatures.
owned=['-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-DFELUCCA_GRAINSTORM_T1=1']
for name,flags in [('off',[]),('on',gate)]:run(common+owned+flags+['tests/grainstorm_t1_cpu2_test.c','-lm','-pthread','-o',o/('t1-'+name)],'t1-build-'+name)
res['t1_pairs']={}
for mode in range(4):
 for failure in range(4):
  for mask in ['auto','rot','5']:
   pair=[run([o/('t1-'+name),str(failure),mask,str(mode)],f't1-{name}-{mode}-{failure}-{mask}') for name in ['off','on']];assert pair[0]==pair[1];res['t1_pairs'][f'{mode}/{failure}/{mask}']=pair[0]
assert res['inputs']=={n:sha(r/n) for n in res['inputs']}
res['headers']={f.name:sha(f) for f in sorted((r/'build/gen').glob('*.h'))}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('PBM strict, HAL, actual shed, 24 mixer, 120 PCM/state, snapshot/UI, MMIO, default-off identity PASS')
