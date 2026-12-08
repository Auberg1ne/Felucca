#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Matched actual P2 UI harness retains drawing/control paths; native only."""
import argparse,pathlib,subprocess,json,ast,re
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='13da3e5e3be454c25f1981eb1ded90386bcefe64'
def run(cmd,name,tree=r):
 q=subprocess.run(list(map(str,cmd)),cwd=tree,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-2000:]);return q.stdout
res={'profile':'GCC -Os actual matched P2 UI host harness; native, not FM1'}
flags=['cc','-Os','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests','-DSHADOW_UI_SOURCE="'+str(o/'ui.h')+'"','-DFELUCCA_GRAINSTORM_SPACE=1','-DFELUCCA_GRAINSTORM_CHAOS=1','-DFELUCCA_GRAINSTORM_MOTION=1','-DFELUCCA_GRAINSTORM_CONDUCTOR=1','-DFELUCCA_GRAINSTORM_COUNTERPOINT=1','-DFELUCCA_GRAINSTORM_RELEASE=1','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
for name,tree,extra in [('parent',b,['-DFELUCCA_GRAINSTORM_MORPH=1','-DFELUCCA_GRAINSTORM_MEMORY=1','-DFELUCCA_GRAINSTORM_CONDUCTING=1']),('sequence',r,['-DFELUCCA_GRAINSTORM_SEQUENCE=1','-DFELUCCA_GRAINSTORM_MORPH=1','-DFELUCCA_GRAINSTORM_MEMORY=1','-DFELUCCA_GRAINSTORM_CONDUCTING=1']),('disabled',r,['-DFELUCCA_GRAINSTORM_MORPH=1','-DFELUCCA_GRAINSTORM_MEMORY=1','-DFELUCCA_GRAINSTORM_CONDUCTING=1'])]:
 parsed=ast.parse((tree/'tests/run_grainstorm_a41.py').read_text());prefix=next(ast.literal_eval(n.value) for n in ast.walk(parsed) if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='prefix' for t in n.targets))
 s=(tree/'tests/ui_test.c').read_text();s=re.sub(r'#include "(\.\./[^"]+)"',lambda m:'#include "'+str((tree/'tests'/m[1]).resolve())+'"',s).replace('static void lcd_sync(void) {}','static void lcd_sync(void) {a41_syncs++;}');(o/'ui.h').write_text(prefix+s)
 s=(tree/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(tree/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s);(o/'a2_no_main.h').write_text((tree/'tests/grainstorm_a2_test.c').read_text().replace('int main(', 'static int a2_main('))
 run(flags+extra+['tests/grainstorm_release_ui_test.c','-lm','-o',o/name],'build-'+name,tree)
 res[name]={'sections':run(['size','-A',o/name],'sections-'+name),'symbols':run(['nm','-S','--size-sort',o/name],'symbols-'+name)}
assert (o/'parent').read_bytes()==(o/'disabled').read_bytes()
res['disabled_identity']='Complete matched native UI ELF byte-identical to parent'
res['stack']={p.name:p.read_text() for p in o.glob('*.su')}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('Matched full UI host resources recorded; not target evidence')
