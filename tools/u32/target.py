#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""U3.2 allowlisted evidence collector. Uses the unchanged builder; never installs, flashes or publishes.
All outputs must be outside the source tree. No release-mode packaging.
"""
import argparse,hashlib,importlib.util,json,os,pathlib,re,shutil,subprocess,sys
ROOT=pathlib.Path(__file__).resolve().parents[2]
BASE='2e0613c99fe4f59141b4a02e2486036f289e85c2'
ENGINE='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
FEATURES=('ALPHA','HOLD','RELEASE','COUNTERPOINT','CONDUCTOR','MOTION','CHAOS','SPACE','CONDUCTING','MEMORY','MORPH','SEQUENCE')
def profile(ota):
 if ota not in ('0','1'):raise ValueError('OTA must be exactly 0 or 1')
 return {**{f'FELUCCA_GRAINSTORM_{x}':'1' for x in FEATURES},'FELUCCA_TARGET_T2':'1','FELUCCA_TARGET_T3':'1','FELUCCA_SIZE':'1','FELUCCA_SLICE':'0','FELUCCA_ICONS':'0','FELUCCA_CDC':'0','FELUCCA_UAC':'0','FELUCCA_CPU2':'1','FELUCCA_OTA':ota,'FELUCCA_FLASH':'1','FELUCCA_FACTORY_22K':'1','FELUCCA_BOOT_ART':'1','FELUCCA_HOME_ART':'1'}
def digest(p):return hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()
def git(*args,cwd=ROOT):return subprocess.check_output(['git',*args],cwd=cwd,text=True).strip()
def builder():
 sys.path.insert(0,str(ROOT/'tools'));spec=importlib.util.spec_from_file_location('u1_builder',ROOT/'tools/build.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
def save(out,name,data):(out/name).write_text(json.dumps(data,indent=2)+'\n')
def run(cmd,out,name,env=None):
 q=subprocess.run(list(map(str,cmd)),cwd=ROOT,env=env,capture_output=True,text=True);(out/(name+'.log')).write_text(q.stdout+q.stderr);save(out,name+'-command.json',list(map(str,cmd)));return q
ALLOWED={'firmware/src/ui_grainstorm_draw.c','firmware/src/ui_storm_laboratory.h'}
def identity():
 head=git('rev-parse','HEAD');git('merge-base','--is-ancestor',BASE,head)
 assert git('rev-parse','HEAD',cwd=ROOT/'firmware/engines')==ENGINE
 paths=['firmware','assets','web','build.sh','build_coffee_grains.sh','tools/build.py','tools/size_fns.py','tools/gen_samples.py']
 changed=set(filter(None,git('diff','--name-only',BASE,'--',*paths).splitlines()))
 untracked=set(filter(None,git('ls-files','--others','--exclude-standard','--',*paths).splitlines()))
 assert (changed|untracked)<=ALLOWED, sorted((changed|untracked)-ALLOWED)
 assert not git('diff','--name-only','HEAD'), 'tracked worktree must be clean; build a reviewed checkpoint'
 return {'source_sha':head,'firmware_parent':BASE,'engine':ENGINE,'production_allowlist':sorted(ALLOWED),'changed_production':sorted(changed),'production_hashes':{f:digest(ROOT/f) for f in ALLOWED}}
def headers():return {str(p.relative_to(ROOT)):digest(p) for p in sorted((ROOT/'build/gen').glob('*.h'))}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('action',choices=['prepare','target']);p.add_argument('--native-lab',choices=['0','1'],default='1');p.add_argument('--ota',choices=['0','1'],required=True);p.add_argument('--out',type=pathlib.Path,required=True);p.add_argument('--compiler-sha256',help='expected clang binary SHA256 from the approved toolchain');p.add_argument('--linker-sha256',help='expected ld binary SHA256 from the approved toolchain');p.add_argument('--sdk-commit',help='expected full SDK Git commit; caller must use an independently approved pin');a=p.parse_args();out=a.out.resolve();assert not out.exists() and not out.is_relative_to(ROOT);out.mkdir(parents=True)
 flags=profile(a.ota);flags['FELUCCA_NATIVE_LAB']=a.native_lab;env={k:v for k,v in os.environ.items() if not k.startswith('FELUCCA_')};env.update(flags);os.environ.clear();os.environ.update(env);os.chdir(ROOT)
 manifest={**identity(),'profile':'OTA'+a.ota,'flags':flags,'phase':a.action,'target_qualified':False};save(out,'manifest.json',manifest);b=builder();save(out,'builder-cflags.json',b.CFLAGS);save(out,'sdk-blob-pins.json',b.SDK_SHA256)
 if a.action=='prepare':
  # The exact existing target asset generator, not a host replacement encoder.
  for n in range(2):
   q=run([sys.executable,'-c','import runpy;runpy.run_path("tools/build.py")["generate"]()'],out,'generate-'+str(n),env);assert q.returncode==0,q.stderr
   h=headers();save(out,'headers-'+str(n)+'.json',h)
   if n:assert h==previous,'non-deterministic generated headers'
   previous=h
  # Host preprocessor evidence only. Actual target binary qualification remains blocked.
  defs=[*b.CFLAGS,*['-D'+k+'='+flags[k] for k in ('FELUCCA_FLASH','FELUCCA_OTA','FELUCCA_CDC','FELUCCA_UAC','FELUCCA_CPU2','FELUCCA_SLICE','FELUCCA_ICONS')]]
  q=run(['cc','-E','-dM','-Ifirmware/hal','-Ifirmware/src','-Ibuild/gen',*defs,'firmware/src/felucca.c'],out,'host-preprocessor',env);assert q.returncode==0,q.stderr
  macros=dict(re.findall(r'^#define (\w+) (.+)$',q.stdout,re.M));expected={**{f'FELUCCA_GRAINSTORM_{x}':'1' for x in FEATURES},'P_COUNT':None}
  for k,v in expected.items():
   if v is not None:assert macros.get(k)==v,(k,macros.get(k))
  save(out,'result.json',{'status':'PASS_HOST_PREPARATION_ONLY','deterministic_headers':len(h),'enabled_features':list(FEATURES),'macros':{k:macros.get(k) for k in flags},'target_binary_feature_verification':'UNAVAILABLE: no target binary','target_qualified':False});return 0
 tc=pathlib.Path(env.get('JIELI_TOOLCHAIN',str(pathlib.Path.home()/'.jieli/toolchain')));sdk=pathlib.Path(env.get('AC79_SDK',str(pathlib.Path.home()/'fw-AC79_AIoT_SDK')))
 problems=[];clang=tc/'pi32v2/bin/clang';ld=tc/'pi32v2/bin/ld'
 if not clang.is_file() or not os.access(clang,os.X_OK):problems.append('PI32V2 compiler missing: '+str(clang))
 if not ld.is_file():problems.append('PI32V2 linker missing: '+str(ld))
 if not (sdk/'cpu/wl82/tools/uboot.boot').is_file():problems.append('AC79 SDK missing: '+str(sdk))
 # Fail closed: the inherited installer is floating and the builder only warns on SDK mismatch.
 for name,value in [('compiler-sha256',a.compiler_sha256),('linker-sha256',a.linker_sha256),('sdk-commit',a.sdk_commit)]:
  if not value:problems.append('independently approved pin required: --'+name)
 if not problems:
  assert digest(clang)==a.compiler_sha256 and digest(ld)==a.linker_sha256,'toolchain binary pin mismatch'
  assert git('rev-parse','HEAD',cwd=sdk)==a.sdk_commit,'SDK commit mismatch'
  b.fm1pkg_make.SDK=sdk
  for name,h in b.SDK_SHA256.items():assert hashlib.sha256(b.fm1pkg_make.sdk_file(name)).hexdigest()==h,name
  manifest.update(compiler_sha256=digest(clang),linker_sha256=digest(ld),sdk_commit=a.sdk_commit,compiler_version=run([clang,'--version'],out,'compiler-version').stdout,linker_version=run([ld,'--version'],out,'linker-version').stdout);save(out,'manifest.json',manifest)
 if problems:
  save(out,'result.json',{'status':'BLOCKED_DEPENDENCIES','problems':problems,'target_qualified':False,'resources':None,'firmware_hashes':None});print('\n'.join(problems),file=sys.stderr);return 2
 # Both profiles use build.sh; unlike the compact wrapper it permits OTA1. Flags above preserve all other compact choices.
 if (ROOT/'build').exists():shutil.move(str(ROOT/'build'),str(out/'preexisting-build'))
 q=run(['./build.sh'],out,'target-build',env)
 # Archive the single existing build tree after report extraction; do not duplicate it.
 warnings=[l for l in (q.stdout+q.stderr).splitlines() if 'warning:' in l];(out/'warnings.txt').write_text('\n'.join(warnings)+'\n')
 save(out,'generated-headers.json',headers());result={'build_exit':q.returncode,'status':'BUILD_FAILED' if q.returncode else 'LINKED_REQUIRES_BINARY_REVIEW','target_qualified':False,'warnings':len(warnings),'headers':headers(),'firmware_hashes':{}}
 if q.returncode==0:
  for f in ['felucca.bin','felucca.elf','felucca.fwsc','loader/ota.bin']:result['firmware_hashes'][f]=digest(ROOT/'build'/f)
  for args,name in [(['-h'],'sections'),(['-t'],'symbols'),(['-d'],'disassembly')]:run([tc/'common/bin/objdump',*args,ROOT/'build/felucca.elf'],out,name)
  binary=(ROOT/'build/felucca.bin').read_bytes();anchors=['STORM','MEMORY','MORPH','SEQUENCE','STEP EDIT','CONDUCTOR','GESTURES'];result['binary_anchors']={x:x.encode() in binary for x in anchors};assert all(result['binary_anchors'].values()),'linked feature anchor missing'
  result['application_bytes']=len(binary);result['capacity']=b.ld_regions()['XIP'][1];result['xip_margin']=result['capacity']-len(binary);assert result['xip_margin']>=0
  result['required_reviews']=['PI32V2 target preprocessor and linked PAGES/dispatch evidence for all feature gates','section/load layout and RAM/POOL margins','package integrity/identity','actual call-chain stack and timing qualification','compare two fresh builds; isolate proven embedded-date field only']
 if q.returncode==0:
  match=re.search(r'image (\d+) B; RAM \.data\+\.bss (\d+) B of (\d+); pool (\d+) B of (\d+)',q.stdout+q.stderr)
  if match:
   app,ram,ramcap,pool,poolcap=map(int,match.groups());reference={'0':(521964,53336,333096),'1':(545684,55848,337552)}[a.ota]
   delta={'application':app-reference[0],'static_ram':ram-reference[1],'pool':pool-reference[2]}
   result['resources']={'application':app,'static_ram':ram,'ram_capacity':ramcap,'pool':pool,'pool_capacity':poolcap,'delta_from_user_reported_U31':delta}
   result['budget_pass']=delta['application']<=6144 and delta['static_ram']<=0 and delta['pool']<=0
   if not result['budget_pass']:result['status']='LINKED_BUDGET_FAILED'
  else:result['status']='LINKED_RESOURCE_REPORT_INCOMPLETE';result['budget_pass']=False
 if (ROOT/'build').exists():shutil.move(str(ROOT/'build'),str(out/'build-evidence'))
 save(out,'result.json',result);print(json.dumps(result,indent=2));return q.returncode or (0 if result.get('budget_pass') else 3)
if __name__=='__main__':raise SystemExit(main())
