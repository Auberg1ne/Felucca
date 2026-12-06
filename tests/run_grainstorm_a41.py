#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Actual firmware UI capture/redraw proof, exact A2 parent, no target claims."""
import argparse,pathlib,subprocess,re,json,hashlib
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve()
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='e6bb743ab531d6b0b20aa76834c3667a362884a0'
assert not subprocess.check_output(['git','status','--porcelain'],cwd=b)
assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def run(cmd,name,tree=r):
 q=subprocess.run(list(map(str,cmd)),cwd=tree,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert q.returncode==0,(name,q.stderr[-3000:]);return q.stdout
names=subprocess.check_output(['git','diff','--name-only','HEAD'],cwd=r,text=True).splitlines()+['firmware/src/ui_grainstorm_draw.c','tests/grainstorm_a41_test.c','tests/run_grainstorm_a41.py']
res={'parent':'e6bb743ab531d6b0b20aa76834c3667a362884a0','inputs':{n:sha(r/n) for n in names},'compiler':run(['cc','--version'],'compiler').splitlines()[0]}
on=['-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
for name,tree in [('parent',b),('a41',r)]:
 d=o/name;d.mkdir();src=(tree/'tests/ui_test.c').read_text();src=re.sub(r'#include "(\.\./[^"]+)"',lambda m:'#include "'+str((tree/'tests'/m[1]).resolve())+'"',src);src=src.replace('static void lcd_sync(void) {}','static void lcd_sync(void) {a41_syncs++;}')
 prefix='''#include <stdint.h>
#include <assert.h>
#include <stdio.h>
static unsigned a41_blits,a41_fills,a41_syncs,a41_pixels,a41_check;
static void a41_text(int x0,int y0,int x1,int y1,const char*s,unsigned f){if(a41_check){if(f&3)fprintf(stderr,"CUT %s %d,%d %d,%d flags=%u\\n",s,x0,y0,x1,y1,f);assert(!(f&3));assert(x0>=0&&y0>=0&&x1<=240&&y1<=124);}}
#define GFX_HOOK_TEXT(x0,y0,x1,y1,s,f) a41_text(x0,y0,x1,y1,s,f)
static void a41_cell(int x0,int y0,int x1,int y1){if(a41_check){assert(x0>=0&&y0>=0&&x1<=240&&y1<=124);}}
#define GFX_HOOK_CELL(x0,y0,x1,y1) a41_cell(x0,y0,x1,y1)
#define GFX_HOOK_BEGIN() ((void)0)
#define GFX_HOOK_PIXELS(n) ((void)0)
static void a41_fill(unsigned x,unsigned y,unsigned w,unsigned h){(void)x;(void)y;(void)w;(void)h;a41_fills++;}
static void a41_blit(unsigned x,unsigned y,unsigned w,unsigned h){assert(x+w<=240&&y+h<=240&&w*h<=240*124);a41_blits++;a41_pixels+=w*h;}
#define UI_FILL_HOOK(x,y,w,h) a41_fill(x,y,w,h)
#define GFX_HOOK_BLIT(x,y,r) a41_blit(x,y,cv_w,cv_h)
'''
 (d/'ui.h').write_text(prefix+src)
 s=(tree/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(tree/'tests/ownership_shadow_test.c')+'"');(d/'grainstorm_alpha_test_no_main.h').write_text(s)
 (d/'a2.h').write_text((tree/'tests/grainstorm_a2_test.c').read_text().replace('int main(', 'static int a2_main('))
 test=(r/'tests/grainstorm_a41_test.c').read_text().replace('"grainstorm_a2_test.c"','"'+str(d/'a2.h')+'"');(d/'test.c').write_text(test)
 flags=['cc','-O1','-g','-Wall','-Wextra','-Wno-unused-variable','-Wno-unused-function','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(d),'-Ibuild/gen','-Ifirmware/src','-Itests',*on,'-DSHADOW_UI_SOURCE="'+str(d/'ui.h')+'"','-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all']
 run(flags+(['-DA41_OLD=1'] if name=='parent' else [])+[d/'test.c','-lm','-o',d/'test'],name+'-build',tree)
 assert not re.search(r'(?:ui_grainstorm(?:_draw)?\.c|grainstorm_a41_test\.c):[0-9]+:[0-9]+: warning:',(o/(name+'-build.log')).read_text())
 shots=d/'pixels';shots.mkdir();res[name]=run([d/'test',shots],name,tree)
 if name=='a41':
  repeat=d/'repeat';repeat.mkdir();assert run([d/'test',repeat],'a41-replay',tree)==res[name];res['pixels']={f.name:sha(f) for f in shots.iterdir()};assert res['pixels']=={f.name:sha(f) for f in repeat.iterdir()}
# Exact disabled whole-UI native code/data and enabled resource comparison.
s='''#define UI_TEST_NO_MAIN 1
#include "UI_SOURCE"
int main(int argc,char**argv){(void)argv;ui_power_on();if(argc==999)ui_input();ui_draw();printf("home %u\\n",host_screen[0]);return 0;}
''';res['resources']={}
for name,tree,active in [('parent-off',b,0),('a41-off',r,0),('parent-on',b,1),('a41-on',r,1)]:
 f=o/(name+'.c');f.write_text(s.replace('UI_SOURCE',str(tree/'tests/ui_test.c')));run(['cc','-Os','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-Ibuild/gen','-Ifirmware/src','-Itests',*(on if active else []),f,'-lm','-o',o/name],name+'-build',tree)
 secs={}
 for l in run(['size','-A',o/name],name+'-size').splitlines():
  x=l.split()
  if len(x)>1 and x[0] in ['.text','.rodata','.data','.bss','.data.rel.ro']:secs[x[0]]=int(x[1])
 blobs={}
 for sec in ['.text','.rodata','.data']:
  path=o/(name+sec);run(['objcopy','-O','binary','--only-section='+sec,o/name,path],name+sec);blobs[sec]=sha(path)
 res['resources'][name]={'sections':secs,'blobs':blobs}
assert res['resources']['parent-off']==res['resources']['a41-off']
res['native_delta']={k:res['resources']['a41-on']['sections'][k]-res['resources']['parent-on']['sections'][k] for k in res['resources']['parent-on']['sections']}
res['stack_usage']={f.name:f.read_text() for f in o.glob('*.su')}
assert res['inputs']=={n:sha(r/n) for n in names}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('A4.1 strict redraw/capture/default-off PASS',res['native_delta'])
