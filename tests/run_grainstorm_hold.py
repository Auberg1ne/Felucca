#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse,pathlib,subprocess,json,re,hashlib
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-3000:]);return q.stdout
s=(r/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s);(o/'a2_no_main.h').write_text((r/'tests/grainstorm_a2_test.c').read_text().replace('int main(', 'static int a2_main('))
flags=['cc','-O1','-g','-Wall','-Wextra','-Wno-unused-variable','-Wno-unused-function','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all']
run(flags+['tests/grainstorm_hold_test.c','-lm','-o',o/'test'],'build');assert not re.search(r'(?:grainstorm_hold\.h|grainstorm_hold_mailbox\.h|grainstorm_hold_test\.c):[0-9]+:[0-9]+: warning:',(o/'build.log').read_text());res={'functional':run([o/'test'],'functional')};assert run([o/'test'],'replay')==res['functional'];(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(res['functional'])

strict=['cc','-O1','-g','-Wall','-Wextra','-Werror','-pthread','-fsanitize=address,undefined','-fno-sanitize-recover=all','tests/grainstorm_hold_mailbox_test.c','-o',o/'mailbox']
run(strict,'mailbox-build');res['mailbox']=run([o/'mailbox'],'mailbox');(o/'results.json').write_text(json.dumps(res,indent=2)+'\n')

# Strict new control/allocator paths without active DSP numeric exclusions.
s=(r/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"')
s+=r'''int main(void){
 start(V_POLY);Q(gh_request_on());gh_begin();Q(gh.enabled);ga.config.energy=0;ga.window=1;
 midi_event(0x90,0,60,100);Q(gh.valid==1&&gh.seed[0].pitch==60);midi_event(0x80,0,60,0);Q(gh.valid==1);
 uint32_t direct=ga.rng,global=mod_seed;int32_t synth[4];memcpy(synth,gr_rng,sizeof synth);ga.config.energy=127;gh.live=0;ga.attempted=0;gh_end_events();Q(ga.accepted==1&&ga.rng==direct&&mod_seed==global&&!memcmp(synth,gr_rng,sizeof synth));
 unsigned n=count_storm();gh_request_off();Q(!gh_request_on());gh_begin();Q(!gh.enabled&&!gh.valid&&count_storm()==n);
 Q(gh_request_on());gh_project_publish();gh_begin();Q(!gh.enabled&&!gh_request_on());gh_end_events();Q(gh_request_on());gh_begin();Q(gh.enabled&&!gh.valid);
 ga_stop();Q(!gh.enabled&&!gh.valid);valid();printf("P1.1 strict control checks=%u PASS\n",checks);return 0;
}
'''
(o/'strict.c').write_text(s);strict_flags=[x for x in flags if not x.startswith('-fno-sanitize=')];run(strict_flags+[o/'strict.c','-lm','-o',o/'strict'],'strict-build');res['strict']=run([o/'strict'],'strict');(o/'results.json').write_text(json.dumps(res,indent=2)+'\n')

run(['cc','-O1','-g','-pthread','-fsanitize=thread','tests/grainstorm_hold_mailbox_test.c','-o',o/'mailbox-tsan'],'mailbox-tsan-build');res['thread_sanitizer']=run([o/'mailbox-tsan'],'mailbox-tsan');(o/'results.json').write_text(json.dumps(res,indent=2)+'\n')
