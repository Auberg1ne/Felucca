#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A1 exact-parent/native qualification. No target, Git or hardware mutations."""
import argparse,hashlib,importlib.util,json,os,pathlib,re,statistics,subprocess
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args()
r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve()
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def git(*args,cwd=b):return subprocess.check_output(['git',*args],cwd=cwd,text=True).strip()
assert git('rev-parse','HEAD')=='4be47769fd22caf2b28d8a9fec47fe24d1710539' and not git('status','--porcelain')
assert git('rev-parse','HEAD',cwd=r/'firmware/engines')=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
assert (r/'firmware/src/eng_grain.c').read_bytes()==(b/'firmware/src/eng_grain.c').read_bytes()
assert not (r/'firmware/hal/fm1_pbm1.h').exists(),'PB-M1 excluded'
assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name,cwd=r,env=None):
 q=subprocess.run(list(map(str,cmd)),cwd=cwd,env=env,capture_output=True,text=True,timeout=900)
 (o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))))
 assert not q.returncode,(name,q.returncode,q.stderr[-2500:]);return q.stdout
owned=['-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
on=['-DFELUCCA_GRAINSTORM_ALPHA=1',*owned]
common=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
legacy=['-fno-sanitize=signed-integer-overflow,shift']
res={'parent':git('rev-parse','HEAD'),'engine':git('rev-parse','HEAD',cwd=r/'firmware/engines'),'compiler':run(['cc','--version'],'compiler').splitlines()[0]}
files=['firmware/src/fx.c','firmware/src/seq.c','firmware/src/midi_control.c','firmware/src/ownership_shadow.h','firmware/src/grainstorm_alpha.h','tools/build.py','tests/grainstorm_alpha_test.c',str(pathlib.Path(__file__).relative_to(r))]
res['inputs']={n:sha(r/n) for n in files}
# Strict new-code warnings: the unchanged monolithic legacy includes have known
# warnings. Reject ANY warning attributed to the A1 module/test; preserve all.
cmd=[x for x in common if x!='-w']+['-Wall','-Wextra','-Wno-unused-function','-Wno-unused-variable',*legacy,*on,'tests/grainstorm_alpha_test.c','-lm','-o',o/'functional']
run(cmd,'functional-build');warn=(o/'functional-build.log').read_text();assert not re.search(r'(?:grainstorm_alpha\.h|grainstorm_alpha_test\.c):[0-9]+:[0-9]+: warning:',warn),warn
res['functional']=run([o/'functional'],'functional');assert run([o/'functional'],'functional-replay')==res['functional']
# Strict sanitizer run without any DSP rendering: same actual ownership paths,
# but release/capacity/activation checks cannot borrow legacy numeric exclusions.
s=(r/'tests/grainstorm_alpha_test.c').read_text().replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"')
s=s[:s.index('int main(void)')]+r'''int main(void){
 start(V_POLY); /* one idle boot block has no active DSP */
 uint32_t seed=mod_seed;int32_t gr[4];memcpy(gr,gr_rng,sizeof gr);
 ga.window=1;Q(ga_admit(1,60,100));Q(mod_seed==seed&&!memcmp(gr,gr_rng,sizeof gr));
 ga.now+=FS;ga.attempted=0;Q(ga_admit(1,60,100));Q(mod_seed==seed);
 Q(ol_owners(component(rid(IO_STORM,1,255,0),0)->group)==2);
 uint64_t t=ga.note[0].ticket;Q(or_release_ticket(t));Q(!ga_request(t));Q(ga_request(ga.note[1].ticket));
 t=ga.note[1].ticket;Q(or_release_ticket(t));Q(!ga_request(t));
 ga.config.energy=0;ga.config.mask=0;ga.now=UINT32_MAX-31;ga_block(32);Q(ga.now==0);
 ga.attempts=UINT32_MAX;ga_count(&ga.attempts);Q(ga.attempts==UINT32_MAX);
 ga.window=1;ga.have_attempt=0;ga.attempted=0;Q(!ga_admit(4,128,0));valid();
 printf("A1 strict control checks=%u state=%zu\n",checks,sizeof ga);return 0;
}
'''
(o/'strict.c').write_text(s);run(common+on+[o/'strict.c','-lm','-o',o/'strict'],'strict-build');res['strict']=run([o/'strict'],'strict')
# Existing threaded renderer, with real A1 hooks/config/control and current live
# keyboard/MIDI transaction entry points; failed and partial C1 jobs retain the
# foundation's existing fallback semantics, not an invented rollback policy.
s=(r/'tests/grainstorm_t1_cpu2_test.c').read_text();prefix=s[:s.index('#define main hostsim_main')];prefix=prefix.replace('"c1_host.h"','"'+str(r/'tests/c1_host.h')+'"')
body=(r/'tests/grainstorm_alpha_test.c').read_text().replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"')
# Reuse actual four-lane/fault scheduler; set mode/failure from args, invoke the
# actual queued MIDI path during render rather than direct simulation.
body=body[:body.index('int main(void)')]+r'''int main(int argc,char**argv){
 Q(argc==4);failure=atoi(argv[1]);setenv("C1_MASK",argv[2],1);start(atoi(argv[3]));
 uint64_t h=14695981039346656037ull;
 for(unsigned b=0;b<2048;b++){
  if(b%151==0){midi_in_q[mi_w++%MQ]=0x09u|0x94u<<8|(48u+b/151)<<16|100u<<24;}
  if(b%151==100)midi_event(0x80,4,48+b/151,0);
  int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);Q(count_storm()<=4&&!ga.failures);valid();
 }
 close_all();printf("A1 CPU2 audio=%016llx attempts=%u accept=%u failures=%u\n",(unsigned long long)h,ga.attempts,ga.accepted,ga.failures);return 0;
}
'''
(o/'cpu2.c').write_text(prefix+body)
run(common+legacy+on+[o/'cpu2.c','-pthread','-lm','-o',o/'cpu2'],'cpu2-build')
res['cpu2']={}
for mode in range(4):
 for fault in range(4):
  for mask in ['auto','rot','5']:
   name=f'cpu2-{mode}-{fault}-{mask}';v=run([o/'cpu2',str(fault),mask,str(mode)],name);assert run([o/'cpu2',str(fault),mask,str(mode)],name+'-replay')==v;res['cpu2'][name]=v
# Exact parent plus enabled-but-idle A1: all96 C0/25/50/100 PCM/RNG/grain/decoder
# histories and four-track cases must match, even though hooks are compiled in.
for name,tree,flags in [('parent',b,[]),('on',r,on)]:
 run(common+legacy+flags+['-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1','-DGRANULAR_QUALITY_UI_SOURCE="'+str(tree/'tests/ui_test.c')+'"','tests/granular_quality_test.c','-lm','-o',o/('pcm-'+name)],'pcm-build-'+name)
res['pcm_pairs']={}
for amount in [0,25,50,100]:
 for kind in range(4):
  for case in range(6):
   pair=[]
   for name in ['parent','on']:
    path=o/(name+'.pcm');out=run([o/('pcm-'+name),str(kind),str(case),path],f'pcm-{name}-{amount}-{kind}-{case}',env={**os.environ,'GRC_VALUE':str(amount)});pair.append((out,sha(path)))
   assert pair[0]==pair[1];res['pcm_pairs'][f'{amount}/{kind}/{case}']={'record':json.loads(pair[0][0]),'sha256':pair[0][1]}
# Complete production TU native compiler assembly, including all data definitions.
for owned_mode in [0,1]:
 outputs=[]
 for name,tree in [('parent',b),('off',r)]:
  dest=o/f'{name}-{owned_mode}.s';run(['cc','-Os','-S','-w','-Wno-implicit-function-declaration','-fno-ident','-DFELUCCA_SLICE=0','-DFELUCCA_ICONS=0','-Ifirmware/hal','-Ifirmware/src','-Ibuild/gen',*(owned if owned_mode else []),'firmware/src/felucca.c','-o',dest],f'asm-{name}-{owned_mode}',cwd=tree);outputs.append(re.sub(r'^# [0-9]+ .*\n','',dest.read_text(),flags=re.M))
 assert outputs[0]==outputs[1],owned_mode
res['default_off_tu']='IDENTICAL in both ordinary and FOUNDATION-enabled profiles'
# Active code footprint/timing: same actual caller fixture without sanitizer;
# idle comparison uses exactly the same engine/ownership profile and inputs.
run(['cc','-Os','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests',*on,'-fstack-usage','tests/grainstorm_alpha_test.c','-lm','-o',o/'native-active'],'native-active-build')
res['native_active_sections']=run(['size','-A',o/'native-active'],'native-active-size')
res['stack_usage']={p.name:p.read_text() for p in o.glob('*.su')}
# Actual architectural validator, unchanged rules.
spec=importlib.util.spec_from_file_location('b',r/'tools/build.py');builder=importlib.util.module_from_spec(spec);spec.loader.exec_module(builder);assert not builder.mmio_check();res['mmio']='PASS'
res['headers']={p.name:sha(p) for p in sorted((r/'build/gen').glob('*.h'))}
assert res['inputs']=={n:sha(r/n) for n in files}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('A1 functional/strict, 48 CPU2 histories + replay, 96 PCM/state pairs, default-off full TU identity PASS')
