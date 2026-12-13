#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Private .5a A/B experiment; copy this script to Codespaces, no publication needed.
No runtime code except the documented brace placement is changed. No flashing.
"""
import argparse,pathlib,tempfile,subprocess,os,json,hashlib,runpy,re,difflib,tarfile,shutil,atexit
P=pathlib.Path
BASE='a0e7a3df89d1fe4ace20057bae38f5b2efe53caa';ENGINE='c46e0086f69bdc26df1cd144dca9e683cc4531dd';SDK='d179b4484759423312073f5fbb232501aa491047'
OLD='''static void ed_handle_fg(const uint8_t *f, uint32_t n)
#else
static void ed_handle(const uint8_t *f, uint32_t n)
#endif   /* f: the bytes between F0 and F7 */
{'''
NEW='''static void ed_handle_fg(const uint8_t *f, uint32_t n)
{
#else
static void ed_handle(const uint8_t *f, uint32_t n)
{
#endif   /* Keep each signature beside its brace for tools/size_fns.py. */'''
a=argparse.ArgumentParser();a.add_argument('--repo',required=True,type=P);a.add_argument('--out',required=True,type=P);a=a.parse_args()
R=a.repo.resolve();O=a.out.resolve();assert not O.exists() and str(O).startswith('/tmp/');O.mkdir(parents=True)
def run(c,cwd=None):return subprocess.check_output(list(map(str,c)),cwd=cwd,text=True,stderr=subprocess.STDOUT)
def save(n,v):(O/n).write_text(v if isinstance(v,str) else json.dumps(v,indent=2)+'\n')
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
os.environ['GIT_OPTIONAL_LOCKS']='0'
original=(run(['git','rev-parse','HEAD'],R),run(['git','status','--porcelain=v1'],R))
flags={**{'FELUCCA_GRAINSTORM_'+x:'1' for x in ('ALPHA','HOLD','RELEASE','COUNTERPOINT','CONDUCTOR','MOTION','CHAOS','SPACE','CONDUCTING','MEMORY','MORPH','SEQUENCE')},**{'FELUCCA_'+x:'1' for x in ('SIZE','CPU2','FLASH','OTA','FACTORY_22K','BOOT_ART','HOME_ART','TARGET_T2','TARGET_T3','NATIVE_LAB')},**{'FELUCCA_'+x:'0' for x in ('SLICE','ICONS','CDC','UAC')}}
env={k:v for k,v in os.environ.items() if not k.startswith('FELUCCA_')};env.update(flags);env.update(PYTHON=os.sys.executable,JIELI_DOCKER='0',GIT_OPTIONAL_LOCKS='0')
tc=P(os.environ['JIELI_TOOLCHAIN']).resolve();sdk=P(os.environ['AC79_SDK']).resolve()
pins={'pi32v2/bin/clang':'c45189ee624de0430deb0db02e6dce171fb5538e7fe323e3964dc8ac6236240f','pi32v2/bin/ld':'fd61aff15616bb6f6b58fd2e9ede7af741c7bf05facb3e0cb3d3c9817c268fd9'}
for f,h in pins.items():assert sha(tc/f)==h,f
assert run(['git','rev-parse','HEAD'],sdk).strip()==SDK
assert not run(['git','diff','HEAD','--'],sdk).strip()
for f,h in {'uboot.boot':'4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4','cfg_tool.bin':'276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b','cfg/eq_cfg_hw.bin':'41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d'}.items():assert sha(sdk/'cpu/wl82/tools'/f)==h,f
save('identity.json',{'source':BASE,'engine':ENGINE,'sdk':SDK,'tools':pins,'flags':flags,'experiment':'A exact .5a; B only editor conditional brace correction','target_savings':'NOT KNOWN UNTIL THIS RUN'})
results={};models={};roots={}
assert shutil.disk_usage('/tmp').free>=4*1024**3,'Need 4 GiB temporary free space'
assert subprocess.run(['git','-C','/workspaces','rev-parse','--is-inside-work-tree'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode!=0
assert shutil.disk_usage('/workspaces').free>=1024**3+128*1024**2,'Need 1 GiB reserve plus 128 MiB evidence allowance'
private=P(tempfile.mkdtemp(prefix='CG-editor-size-private-',dir='/workspaces'))
def preserve():
 try:
  pkg=O/'evidence.tar.gz'
  with tarfile.open(pkg,'w:gz') as t:
   for p in O.iterdir():
    if p.is_file() and p!=pkg:t.add(p,arcname='reports/'+p.name)
   for label in ['A','B']:
    b=O/label/'build'
    for rel in ['felucca.bin','felucca.elf','felucca.fwsc','loader/loader.bin','loader/loader.elf','loader/ota.bin','felucca.ll','felucca_size.ll','gen']:
     if (b/rel).exists():t.add(b/rel,arcname=label+'/'+rel)
  size=pkg.stat().st_size
  assert size<=128*1024**2 and shutil.disk_usage(private).free-size>=1024**3,'Private evidence reserve limit'
  shutil.copyfile(pkg,private/pkg.name);(private/'SHA256SUMS').write_text(sha(pkg)+'  evidence.tar.gz\n')
  print('Private compressed evidence:',private,'bytes:',size,flush=True);return True
 except Exception as e:print('PRESERVATION BLOCKER:',e,'temporary evidence:',O);return False
atexit.register(preserve)
for label in ['A','B']:
 s=O/label;run(['git','init','-q',s]);run(['git','fetch','--no-tags','--depth=1',R if subprocess.run(['git','cat-file','-e',BASE+'^{commit}'],cwd=R,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode==0 else 'https://github.com/Auberg1ne/Felucca.git',BASE],s);run(['git','checkout','--detach',BASE],s)
 assert run(['git','ls-tree',BASE,'firmware/engines'],s).split()[2]==ENGINE
 e=s/'firmware/engines';e.mkdir(exist_ok=True);run(['git','init','-q',e])
 local=R/'firmware/engines';found=local.exists() and subprocess.run(['git','cat-file','-e',ENGINE+'^{commit}'],cwd=local,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode==0
 run(['git','fetch','--no-tags','--depth=1',local if found else 'https://github.com/hugelton/Felucca-Engines.git',ENGINE],e);run(['git','checkout','--detach',ENGINE],e)
 if label=='B':
  p=s/'firmware/src/editor.c';t=p.read_text();assert t.count(OLD)==1;p.write_text(t.replace(OLD,NEW))
 assert run(['git','diff','--name-only','HEAD'],s).splitlines()==(['firmware/src/editor.c'] if label=='B' else [])
 save(label+'-source.patch',run(['git','diff','HEAD','--'],s))
 # Stock build emits the authoritative raw and marked target IR. Verify its
 # graph and marking before accepting experiment results; no target code runs.
 strict="import os,runpy,subprocess; b=runpy.run_path('tools/build.py'); raise SystemExit(subprocess.call([os.environ['JIELI_TOOLCHAIN']+'/pi32v2/bin/clang','-target','pi32v2',*b['CFLAGS'],'-fsyntax-only','-Werror=implicit-function-declaration','-Ifirmware/hal','-Ifirmware/src','firmware/loader/loader.c']))"
 with (O/(label+'-loader-strict.log')).open('w') as f:rc=subprocess.run([os.sys.executable,'-c',strict],cwd=s,env=env,stdout=f,stderr=subprocess.STDOUT).returncode
 assert rc==0,'Strict loader check failed: '+label
 print('Building',label,'log:',O/(label+'-build.log'),flush=True)
 with (O/(label+'-build.log')).open('w') as f:rc=subprocess.run(['./build.sh','--sdk',str(sdk)],cwd=s,env=env,stdout=f,stderr=subprocess.STDOUT).returncode
 save(label+'-BUILD-EXIT',str(rc)+'\n');assert rc==0,label
 b=s/'build';roots[label]=b
 # Load stock scanner with its own source root. No target code executes here.
 m=runpy.run_path(str(s/'tools/size_fns.py'));raw=(b/'felucca.ll').read_text();marked=(b/'felucca_size.ll').read_text()
 reach=m['isr_reach'](raw)
 for root in m['ISR_ROOTS']:assert root in reach,root
 for name in ['fm1_main','ed_service','ed_handle','ed_handle_fg']:assert name not in reach,(label,name)
 # Inspect marked definition lines directly, including inserted minsize.
 lines={re.search(r'@"?([\w.]+)"?\(',x).group(1):x for x in marked.splitlines() if x.startswith('define ') and re.search(r'@"?([\w.]+)"?\(',x)}
 assert 'ed_handle_fg' in lines
 markednames={n for n,line in lines.items() if re.search(r'\bminsize\b',line)}
 assert ('ed_handle_fg' in markednames)==(label=='B')
 save(label+'-reachability.json',{'ISR_roots':m['ISR_ROOTS'],'ISR_reach':sorted(reach),'minsize_names':sorted(markednames),'handler_definition':lines['ed_handle_fg']})
 models[label]=markednames
 od=tc/'common/bin/objdump';symbols=run([od,'-t',b/'felucca.elf']);hdr=run([od,'-h',b/'felucca.elf'])
 save(label+'-symbols.txt',symbols);save(label+'-sections.txt',hdr);save(label+'-disassembly.txt',run([od,'-d',b/'felucca.elf']))
 sections={}
 for ln in hdr.splitlines():
  x=ln.split()
  if x and x[0].isdigit():
   assert len(x)>=5 and x[1].startswith('.') and x[1] not in sections,ln
   sections[x[1]]={'bytes':int(x[2],16),'address':int(x[3],16)}
 syms={}
 for ln in symbols.splitlines():
  x=ln.split()
  if len(x)>=4 and re.fullmatch('[0-9a-fA-F]+',x[0]):
   if x[-1] in ['_bss_end','_pool_start','_pool_end']:assert x[-1] not in syms
   syms[x[-1]]=int(x[0],16)
 for name in ['.text','.ram_text','.c1_text','.data','.bss','.pool','.noinit']:assert name in sections,name
 sizes={}
 for ln in symbols.splitlines():
  x=ln.split()
  if len(x)>=4 and re.fullmatch('[0-9a-fA-F]+',x[0]) and re.fullmatch('[0-9a-fA-F]+',x[-2]) and int(x[-2],16):sizes[x[-1]]=int(x[-2],16)
 h={p.name:sha(p) for p in (b/'gen').glob('*.h')};assert len(h)==7
 results[label]={'application':(b/'felucca.bin').stat().st_size,'static_ram':syms['_bss_end']-0x1c08000,'pool':syms['_pool_end']-syms['_pool_start'],'noinit':sections['.noinit']['bytes'],'sections':sections,'symbols':sizes,'headers':h,'artifacts':{p:sha(b/p) for p in ['felucca.bin','felucca.elf','felucca.fwsc','loader/loader.bin','loader/loader.elf','loader/ota.bin']}}
assert models['B']-models['A']=={'ed_handle_fg'} and not models['A']-models['B']
assert results['A']['headers']==results['B']['headers']
for k,v in {'application':556164,'static_ram':55688,'pool':337544,'noinit':15568}.items():assert results['A'][k]==v,(k,results['A'][k],v)
for name,expected in [('.ram_text',3040),('.c1_text',416)]:assert results['A']['sections'][name]['bytes']==expected,name
for k in ['static_ram','pool','noinit']:assert results['A'][k]==results['B'][k],k
assert results['A']['sections']['.ram_text']['bytes']==3040 and results['A']['sections']['.c1_text']['bytes']==416
save('results.json',results)
saving=results['A']['application']-results['B']['application']
save('comparison.json',{'measured_application_savings':saving,'candidate_planning_headroom':556592-results['B']['application'],'affected_symbol_deltas':{n:results['B']['symbols'].get(n,0)-results['A']['symbols'].get(n,0) for n in set(results['A']['symbols'])|set(results['B']['symbols']) if results['A']['symbols'].get(n)!=results['B']['symbols'].get(n)},'symbol_deltas_not_additive':True})
for name in ['felucca.ll','felucca_size.ll']:
 with (O/(name+'.diff')).open('w') as f:
  for line in difflib.unified_diff((roots['A']/name).read_text().splitlines(True),(roots['B']/name).read_text().splitlines(True),fromfile='A/'+name,tofile='B/'+name,n=2):f.write(line)
assert (run(['git','rev-parse','HEAD'],R),run(['git','status','--porcelain=v1'],R))==original
assert saving>0 and results['B']['application']<=556592,'No demonstrated benefit or budget exceeded; stop'
print('Measured target savings:',saving,'bytes. RAM/POOL/NOINIT unchanged. Private results:',O)

assert preserve(),'Private evidence preservation failed'
atexit.unregister(preserve)
