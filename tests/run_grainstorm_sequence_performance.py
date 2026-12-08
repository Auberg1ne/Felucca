#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,subprocess,argparse,json
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-3000:]);return q.stdout
s=(r/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s);(o/'a2_no_main.h').write_text((r/'tests/grainstorm_a2_test.c').read_text().replace('int main(', 'static int a2_main('));(o/'hold_no_main.h').write_text((r/'tests/grainstorm_hold_test.c').read_text().replace('int main(void)', 'static int unused_hold_main(void)'))
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests','-DFELUCCA_GRAINSTORM_SEQUENCE=1','-DFELUCCA_GRAINSTORM_MORPH=1','-DFELUCCA_GRAINSTORM_MEMORY=1','-DFELUCCA_GRAINSTORM_CONDUCTING=1','-DFELUCCA_GRAINSTORM_SPACE=1','-DFELUCCA_GRAINSTORM_CHAOS=1','-DFELUCCA_GRAINSTORM_MOTION=1','-DFELUCCA_GRAINSTORM_CONDUCTOR=1','-DFELUCCA_GRAINSTORM_COUNTERPOINT=1','-DFELUCCA_GRAINSTORM_RELEASE=1','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all']

(o/'stimulus.c').write_text((r/'tests/grainstorm_sequence_performance_test.c').read_text())
run(f+[o/'stimulus.c','-lm','-o',o/'candidate'],'build-candidate');res={}
for mode in range(3):
 for gesture in range(3):
  for id in [0,1,6]:
   name=f'audio-{mode}-{gesture}-{id}';v=run([o/'candidate',mode,gesture,id,0,0],name);assert v==run([o/'candidate',mode,gesture,id,0,0],name+'-replay');res[name]=v
for mode in range(3):
 for gesture in range(3):
  for id in [6]:
   name=f'full-{mode}-{gesture}-{id}';v=run([o/'candidate',mode,gesture,id,0,1],name);assert v==run([o/'candidate',mode,gesture,id,0,1],name+'-replay');res[name]=v
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('540 score audio histories +9 long looping complete-score histories, exact replay PASS')
