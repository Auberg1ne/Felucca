#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A4.2 actual navigation/recovery/storage/editor and exact-parent qualification."""
import argparse,pathlib,subprocess,re,json,hashlib,ast,importlib.util
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve()
parent='3f270384e3c153ae7936a8014d17436fc2d8dff9';assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()==parent;assert not subprocess.check_output(['git','status','--porcelain'],cwd=b);assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def run(cmd,name,tree=r):
 q=subprocess.run(list(map(str,cmd)),cwd=tree,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-3000:]);return q.stdout
files=subprocess.check_output(['git','diff','--name-only','HEAD'],cwd=r,text=True).splitlines()+['tests/grainstorm_a42_test.c','tests/grainstorm_a42_editor_test.c','tests/run_grainstorm_a42.py'];res={'parent':parent,'engine':subprocess.check_output(['git','rev-parse','HEAD'],cwd=r/'firmware/engines',text=True).strip(),'inputs':{n:sha(r/n) for n in files},'compiler':run(['cc','--version'],'compiler').splitlines()[0]};assert res['engine']=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
on=['-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
# Reuse the committed A4.1 host instrumentation, without executing its runner.
module=ast.parse((r/'tests/run_grainstorm_a41.py').read_text());prefix=next(ast.literal_eval(n.value) for n in ast.walk(module) if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='prefix' for t in n.targets))
s=(r/'tests/ui_test.c').read_text();s=re.sub(r'#include "(\.\./[^"]+)"',lambda m:'#include "'+str((r/'tests'/m[1]).resolve())+'"',s).replace('static void lcd_sync(void) {}','static void lcd_sync(void) {a41_syncs++;}');(o/'ui.h').write_text(prefix+s)
s=(r/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s)
(o/'a2_no_main.h').write_text((r/'tests/grainstorm_a2_test.c').read_text().replace('int main(', 'static int a2_main('))
flags=['cc','-O1','-g','-Wall','-Wextra','-Wno-unused-variable','-Wno-unused-function','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests',*on,'-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all']
run(flags+['-DSHADOW_UI_SOURCE="'+str(o/'ui.h')+'"','tests/grainstorm_a42_test.c','-lm','-o',o/'navigation'],'navigation-build');assert not re.search(r'(?:ui_grainstorm(?:_draw)?\.c|grainstorm_a42_test\.c):[0-9]+:[0-9]+: warning:',(o/'navigation-build.log').read_text())
shots=o/'pixels';shots.mkdir();res['navigation']=run([o/'navigation',shots],'navigation');repeat=o/'repeat';repeat.mkdir();assert run([o/'navigation',repeat],'navigation-replay')==res['navigation'];res['pixels']={f.name:sha(f) for f in shots.iterdir()};assert res['pixels']=={f.name:sha(f) for f in repeat.iterdir()}
run(flags+['tests/grainstorm_a42_editor_test.c','-lm','-o',o/'editor'],'editor-build');res['editor']=run([o/'editor'],'editor')
# Default-off legacy ARP navigation remains intact.
s='''#define UI_TEST_NO_MAIN 1
#include "UI_SOURCE"
int main(void){ui_power_on();unsigned p=page_first(FAM_ARP);assert(PAGES[p].id[0]==P_AMODE&&page_visible(p));ui.home=1;press(B_ARP);assert(ui.page==p);for(unsigned n=0;n<16;n++){page_turn(1);assert(cur_page()->id[0]==(n%2?P_AMODE:P_ASWING));}page_turn(-1);assert(cur_page()->id[0]==P_ASWING);printf("legacy ARP pages remain visible, ids %u/%u parameters %u\\n",p,ui.page,P_COUNT);return 0;}
''';(o/'legacy.c').write_text(s.replace('UI_SOURCE',str(r/'tests/ui_test.c')));run(['cc','-O1','-w','-Wno-implicit-function-declaration','-Ibuild/gen','-Ifirmware/src','-Itests',o/'legacy.c','-lm','-o',o/'legacy'],'legacy-build');res['legacy_navigation']=run([o/'legacy'],'legacy')
# Matched native full UI resources, same retained foreground + mixer calls.
s='''#define UI_TEST_NO_MAIN 1
#include "UI_SOURCE"
int main(int argc,char**argv){(void)argv;ui_power_on();if(argc==999)ui_input();ui_draw();printf("home %u\\n",host_screen[0]);return 0;}
''';res['resources']={};res['arp_native_symbols']={}
for name,tree,active in [('parent-off',b,0),('a42-off',r,0),('parent-on',b,1),('a42-on',r,1)]:
 f=o/(name+'.c');f.write_text(s.replace('UI_SOURCE',str(tree/'tests/ui_test.c')));run(['cc','-Os','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-Ibuild/gen','-Ifirmware/src','-Itests',*(on if active else []),f,'-lm','-o',o/name],name+'-build',tree)
 secs={}
 for l in run(['size','-A',o/name],name+'-size').splitlines():
  x=l.split()
  if len(x)>1 and x[0] in ['.text','.rodata','.data','.bss','.data.rel.ro']:secs[x[0]]=int(x[1])
 blobs={}
 for sec in ['.text','.rodata','.data']:
  path=o/(name+sec);run(['objcopy','-O','binary','--only-section='+sec,o/name,path],name+sec);blobs[sec]=sha(path)
 res['resources'][name]={'sections':secs,'blobs':blobs}
 if active:res['arp_native_symbols'][name]=[l for l in run(['nm','-S','--size-sort',o/name],name+'-nm').splitlines() if re.search(r' (?:arp_|held_|graph_arp|N_AMODE)',l)]
assert res['resources']['parent-off']==res['resources']['a42-off'];res['native_delta']={k:res['resources']['a42-on']['sections'][k]-res['resources']['parent-on']['sections'][k] for k in res['resources']['parent-on']['sections']}
res['stack_usage']={f.name:f.read_text() for f in o.glob('*.su')}
spec=importlib.util.spec_from_file_location('b',r/'tools/build.py');builder=importlib.util.module_from_spec(spec);spec.loader.exec_module(builder);assert not builder.mmio_check();res['mmio']='PASS'
assert res['inputs']=={n:sha(r/n) for n in files};(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('A4.2 navigation/recovery/editor/storage/default-off PASS',res['native_delta'])
