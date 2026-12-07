#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse,pathlib,subprocess,json
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-3000:]);return q.stdout
s=(r/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s);(o/'a2_no_main.h').write_text((r/'tests/grainstorm_a2_test.c').read_text().replace('int main(', 'static int a2_main('))
(o/'release_no_main.h').write_text((r/'tests/grainstorm_release_test.c').read_text().replace('int main(void)', 'static int release_main(void)'))
flags=['cc','-O1','-g','-Wall','-Wextra','-Wno-unused-variable','-Wno-unused-function','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests','-DFELUCCA_GRAINSTORM_SPACE=1','-DFELUCCA_GRAINSTORM_CHAOS=1','-DFELUCCA_GRAINSTORM_MOTION=1','-DFELUCCA_GRAINSTORM_CONDUCTOR=1','-DFELUCCA_GRAINSTORM_COUNTERPOINT=1','-DFELUCCA_GRAINSTORM_RELEASE=1','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-fsanitize=address,undefined','-fno-sanitize-recover=all']
run(flags+['-fno-sanitize=signed-integer-overflow,shift','tests/grainstorm_space_test.c','-lm','-o',o/'test'],'build');res={'functional':run([o/'test'],'functional')};assert run([o/'test'],'replay')==res['functional'];(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(res['functional'])

run(flags+['-fno-sanitize=signed-integer-overflow,shift','tests/grainstorm_space_owners_test.c','-lm','-o',o/'owners'],'owners-build');res['owners']=run([o/'owners'],'owners');assert run([o/'owners'],'owners-replay')==res['owners']
run(flags+['-fno-sanitize=signed-integer-overflow,shift','tests/grainstorm_space_composition_test.c','-lm','-o',o/'composition'],'composition-build');res['composition']=run([o/'composition'],'composition');assert run([o/'composition'],'composition-replay')==res['composition']
for san in ['address,undefined','thread']:
 cmd=['cc','-O1','-g','-pthread','-fsanitize='+san,'-fno-sanitize-recover=all','tests/grainstorm_hold_mailbox_test.c','-o',o/('mail-'+san)]
 run(cmd,'mailbox-build-'+san);res['mailbox_'+san]=run([o/('mail-'+san)],'mailbox-'+san)
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n')

run(['cc','-O1','-g','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-fno-sanitize-recover=all','tests/grainstorm_space_math_test.c','-o',o/'math'],'math-build');res['math']=run([o/'math'],'math')
for san in ['address,undefined','thread']:
 run(['cc','-O1','-g','-pthread','-fsanitize='+san,'-fno-sanitize-recover=all','tests/grainstorm_space_snapshot_test.c','-o',o/('snapshot-'+san)],'snapshot-build-'+san)
 res['snapshot_'+san]=run([o/('snapshot-'+san)],'snapshot-'+san)
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n')
