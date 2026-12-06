#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A2 exact-parent/native qualification, output outside source; no Git mutations."""
import argparse,hashlib,importlib.util,json,os,pathlib,re,subprocess
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve()
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='d37be71892a4a3ff7f36244d25ed688dce45533e'
assert not subprocess.check_output(['git','status','--porcelain'],cwd=b)
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=r/'firmware/engines',text=True).strip()=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def run(cmd,name,cwd=r,strict=True):
 q=subprocess.run(list(map(str,cmd)),cwd=cwd,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))))
 if strict:assert not q.returncode,(name,q.returncode,q.stderr[-3000:])
 return q
files=[*subprocess.check_output(['git','diff','--name-only'],cwd=r,text=True).splitlines(),'firmware/src/grainstorm_mailbox.h','firmware/src/grainstorm_control.h','firmware/src/ui_grainstorm.c','tests/grainstorm_a2_test.c','tests/grainstorm_mailbox_test.c','tests/run_grainstorm_a2.py']
res={'parent':'d37be71892a4a3ff7f36244d25ed688dce45533e','inputs':{n:sha(r/n) for n in files},'compiler':run(['cc','--version'],'compiler').stdout.splitlines()[0]}
strict=['cc','-O1','-g','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-fno-sanitize-recover=all']
run(strict+['-pthread','tests/grainstorm_mailbox_test.c','-o',o/'mailbox'],'mailbox-build');res['mailbox']=run([o/'mailbox'],'mailbox').stdout
run(['cc','-O1','-g','-fsanitize=thread','-pthread','tests/grainstorm_mailbox_test.c','-o',o/'tsan'],'tsan-build');q=run([o/'tsan'],'tsan',strict=False)
if q.returncode and ('unexpected memory mapping' in q.stderr or 'personality' in q.stderr):res['tsan']='UNAVAILABLE: '+q.stderr.strip()
else:assert not q.returncode,q.stderr;res['tsan']='PASS'
s=(r/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s)
owned=['-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
on=['-DFELUCCA_GRAINSTORM_ALPHA=1',*owned]
common=['cc','-O1','-g','-Wall','-Wextra','-Wno-unused-variable','-Wno-unused-function','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all']
run(common+on+['tests/grainstorm_a2_test.c','-lm','-o',o/'ui'],'ui-build')
warnings=(o/'ui-build.log').read_text();assert not re.search(r'(?:grainstorm_(?:mailbox|control|a2)|ui_grainstorm)\.(?:h|c):[0-9]+:[0-9]+: warning:',warnings),warnings
shots=o/'pixels';shots.mkdir();res['ui']=run([o/'ui',shots],'ui').stdout;res['pixels']={f.name:sha(f) for f in shots.iterdir()};assert len(res['pixels'])==12
shots2=o/'pixels-repeat';shots2.mkdir();assert run([o/'ui',shots2],'ui-replay').stdout==res['ui'];assert {f.name:sha(f) for f in shots2.iterdir()}==res['pixels']
# Full TU code/data definitions identical when disabled: ordinary + full
# FOUNDATION configurations. Retain target asm as text, never execute it.
for mode in [0,1]:
 pair=[]
 for name,tree in [('parent',b),('off',r)]:
  path=o/f'{name}-{mode}.s';run(['cc','-Os','-S','-w','-Wno-implicit-function-declaration','-fno-ident','-DFELUCCA_SLICE=0','-DFELUCCA_ICONS=0','-Ifirmware/hal','-Ifirmware/src','-Ibuild/gen',*(owned if mode else []),'firmware/src/felucca.c','-o',path],f'asm-{name}-{mode}',tree);pair.append(re.sub(r'^# [0-9]+ .*\n','',path.read_text(),flags=re.M))
 assert pair[0]==pair[1],mode
res['default_off_tu']='IDENTICAL in ordinary + FOUNDATION profiles'
# Matched native whole-UI executable resources and sections. The exact same
# actual foreground loop/input/mixer caller in both trees keeps the UI alive.
s='''#define UI_TEST_NO_MAIN 1
#include "UI_SOURCE"
int main(int argc,char**argv){(void)argv;ui_power_on();if(argc==999)ui_input();ui_draw();printf("home %u\\n",host_screen[0]);return 0;}
'''
res['resources']={}
for name,tree,flag in [('parent',b,0),('off',r,0),('a1',b,1),('a2',r,1)]:
 path=o/(name+'.c');path.write_text(s.replace('UI_SOURCE',str(tree/'tests/ui_test.c')))
 run(['cc','-Os','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-Ibuild/gen','-Ifirmware/src','-Itests',*(on if flag else []),path,'-lm','-o',o/name],'native-build-'+name)
 d={'sections':{},'blobs':{}}
 for line in run(['size','-A',o/name],'size-'+name).stdout.splitlines():
  x=line.split()
  if len(x)>1 and x[0] in ['.text','.rodata','.data','.bss','.data.rel.ro']:d['sections'][x[0]]=int(x[1])
 for sec in ['.text','.rodata','.data']:
  f=o/(name+sec);run(['objcopy','-O','binary','--only-section='+sec,o/name,f],'objcopy-'+name+sec);d['blobs'][sec]=sha(f)
 res['resources'][name]=d
assert res['resources']['parent']==res['resources']['off']
res['native_delta']={k:res['resources']['a2']['sections'][k]-res['resources']['a1']['sections'][k] for k in res['resources']['a2']['sections']}
res['stack_usage']={f.name:f.read_text() for f in o.glob('*.su')}
spec=importlib.util.spec_from_file_location('b',r/'tools/build.py');builder=importlib.util.module_from_spec(spec);spec.loader.exec_module(builder);assert not builder.mmio_check();res['mmio']='PASS'
res['headers']={p.name:sha(p) for p in (r/'build/gen').glob('*.h')}
assert res['inputs']=={n:sha(r/n) for n in files}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('A2 mailbox/UI/ownership/capacity/pixels/concurrency/disabled identity PASS')
