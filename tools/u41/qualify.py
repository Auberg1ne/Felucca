#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused U4.1 host proof. Reuses existing generated headers/engine; never builds target firmware."""
import argparse,pathlib,subprocess,json
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[2];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name):
 c=list(map(str,cmd));q=subprocess.run(c,cwd=r,capture_output=True,text=True,timeout=180);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(c));assert q.returncode==0,(name,q.stderr[-1500:]);return q.stdout
res={'source':run(['node','tools/u41/verify_source.mjs'],'source'),'policy':run(['node','web/test_physical_connection.mjs'],'policy')}
assert (r/'build/gen/felucca_tables.h').exists(),'reuse existing qualified generated headers; do not install SDK for browser tests'
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-Ibuild/gen','-Ifirmware/src']
run(f+['-fsanitize=address,undefined','-fno-sanitize-recover=all','tests/editor_stable_test.c','-lm','-o',o/'stable'],'build-stable');res['stable']=run([o/'stable'],'stable')
run(f+['tests/grain_win_i3a_gateway.c','-lm','-o',o/'gateway'],'build-gateway');res['native_readonly']=run(['node','tools/u41/native_protocol.mjs',o/'gateway'],'native-readonly')
for n in ['test_backup','test_grain_only','test_sample_order','test_win_persistence']:res[n]=run(['node','web/'+n+'.mjs'],n)
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('PASS focused U4.1 source, policy, actual stable C/gateway and available safety regressions')
