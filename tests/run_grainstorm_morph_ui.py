#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse,pathlib,subprocess,re,json,hashlib,ast
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-3000:]);return q.stdout
# Reuse A4.1's exact LCD/canvas instrumentation and firmware UI, no drawing mock.
tree=ast.parse((r/'tests/run_grainstorm_a41.py').read_text());prefix=next(ast.literal_eval(n.value) for n in ast.walk(tree) if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='prefix' for t in n.targets))
s=(r/'tests/ui_test.c').read_text();s=re.sub(r'#include "(\.\./[^"]+)"',lambda m:'#include "'+str((r/'tests'/m[1]).resolve())+'"',s).replace('static void lcd_sync(void) {}','static void lcd_sync(void) {a41_syncs++;}');(o/'ui.h').write_text(prefix+s)
s=(r/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s);(o/'a2_no_main.h').write_text((r/'tests/grainstorm_a2_test.c').read_text().replace('int main(', 'static int a2_main('))
(o/'memory_ui_no_main.h').write_text((r/'tests/grainstorm_memory_ui_test.c').read_text().replace('int main(', 'static int prior_memory_main('))
(o/'conduct_ui_no_main.h').write_text((r/'tests/grainstorm_conduct_ui_test.c').read_text().replace('int main(', 'static int prior_p50_main('))
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests','-DSHADOW_UI_SOURCE="'+str(o/'ui.h')+'"','-DFELUCCA_GRAINSTORM_MORPH=1','-DFELUCCA_GRAINSTORM_MEMORY=1','-DFELUCCA_GRAINSTORM_CONDUCTING=1','-DFELUCCA_GRAINSTORM_SPACE=1','-DFELUCCA_GRAINSTORM_CHAOS=1','-DFELUCCA_GRAINSTORM_MOTION=1','-DFELUCCA_GRAINSTORM_CONDUCTOR=1','-DFELUCCA_GRAINSTORM_COUNTERPOINT=1','-DFELUCCA_GRAINSTORM_RELEASE=1','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all']
run(f+['tests/grainstorm_morph_ui_test.c','-lm','-o',o/'test'],'build');shots=o/'screens';shots.mkdir();res={'functional':run([o/'test',shots],'functional')};first={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in shots.glob('*.rgb565')};assert run([o/'test',shots],'replay')==res['functional'];assert first=={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in shots.glob('*.rgb565')};res['screens']={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in shots.glob('*.rgb565')};(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(res['functional'])



run(f+['tests/grainstorm_memory_ui_test.c','-lm','-o',o/'prior-memory'],'prior-memory-build');prior=o/'prior-memory-screens';prior.mkdir();res['prior_memory_ui']=run([o/'prior-memory',prior],'prior-memory');(o/'results.json').write_text(json.dumps(res,indent=2)+'\n')
