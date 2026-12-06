#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,subprocess,argparse,os,sys,importlib.util,json,hashlib,shutil
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True);sys.dont_write_bytecode=True;sys.path.insert(0,str(r/'tools'));os.environ['FELUCCA_FACTORY_22K']='1'
spec=importlib.util.spec_from_file_location('parent_gen',str(b/'tools/gen_samples.py'));g=importlib.util.module_from_spec(spec);spec.loader.exec_module(g);builder=g.Builder()
for n,k in g.CC0_SETS:
 builder.alias_set(g.COFFEE_FACTORY_FILES.get(n,(n,))[0]) if k=='alias' else builder.preview_set(n,k)
d=o/'parent-gen';d.mkdir();(d/'felucca_samples.h').write_text(builder.header())
flags=['cc','-Os','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-Ibuild/gen','-Ifirmware/src','-Itests','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-3000:]);return q.stdout
res={}
for name,tree,extra in [('parent',b,['-I'+str(d)]),('candidate',r,[])]:
 src=o/(name+'.c');src.write_text('#define UI_TEST_NO_MAIN 1\n#include "'+str(tree/'tests/ui_test.c')+'"\nint main(int argc,char**argv){(void)argv;ui_power_on();if(argc==999)ui_input();ui_draw();printf("track=%zu grain=%zu reservation=%zu user=%u project=%zu preset=%zu\\n",sizeof(track_t),sizeof(gr_part_t),sizeof eng_mem,SMP_USER_SLOTS,sizeof(project_store_t),sizeof(up_rec_t));return 0;}\n')
 run(flags[:1]+extra+flags[1:]+[src,'-lm','-o',o/name],'build-'+name);res[name]={'sections':run(['size','-A',o/name],'size-'+name),'state':run([o/name],'state-'+name)}
assert res['parent']['state']==res['candidate']['state'];res['stack']={p.name:p.read_text() for p in o.glob('*.su')};(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(res['candidate']['state'])
