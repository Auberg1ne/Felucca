#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused U4.2 evidence; reuse exact generated headers and pinned engine. No target build."""
import argparse,pathlib,subprocess,json,hashlib
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[2];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name):
 c=list(map(str,cmd));q=subprocess.run(c,cwd=r,capture_output=True,text=True,timeout=240);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(c));assert q.returncode==0,(name,q.stderr[-2000:]);return q.stdout.strip()
res={}
for name,cmd in [('source',['node','tools/u41/verify_source.mjs']),('policy',['node','web/test_physical_connection.mjs']),('queue',['node','web/test_physical_parameters.mjs'])]:res[name]=run(cmd,name)
assert subprocess.check_output(['git','-C','firmware/engines','rev-parse','HEAD'],cwd=r,text=True).strip()=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
flags=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-fno-omit-frame-pointer','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Ibuild/gen','-Ifirmware/src']
for name,source in [('stable','tests/editor_stable_test.c'),('gateway','tests/grain_win_i3a_gateway.c')]:run(flags+[source,'-lm','-o',o/name],'build-'+name)
run(flags+['tests/descdump.c','-lm','-o',o/'descdump'],'build-descdump');(o/'desc.json').write_text(run([o/'descdump'],'descdump'))
res['strict_native_stable']=run([o/'stable'],'stable');res['native_parameters']=run(['node','tools/u42/native_parameters.mjs',o/'gateway',o/'desc.json',o/'browser-tables.json'],'native-parameters');res['native_readonly']=run(['node','tools/u41/native_protocol.mjs',o/'gateway'],'native-readonly')
for n in ['test_backup','test_grain_only','test_sample_order','test_win_persistence']:res[n]=run(['node','web/'+n+'.mjs'],n)
res['source_checkpoint']=subprocess.check_output(['git','rev-parse','HEAD'],cwd=r,text=True).strip();res['candidate_js_sha256']={f:hashlib.sha256((r/f).read_bytes()).hexdigest() for f in ['web/editor.html','web/physical_connection.js','web/physical_parameters.js','web/make_site.py']};
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps(res,indent=2))
