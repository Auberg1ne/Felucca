#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,subprocess,json,argparse,hashlib
p=argparse.ArgumentParser();p.add_argument('--parent-tree',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[2];o=a.out.resolve();assert not o.exists();o.mkdir(parents=True);res={}
for name,tree in [('parent',a.parent_tree.resolve()),('on',r)]:
 d=o/name;d.mkdir();cmd=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-Ibuild/gen','-Ifirmware/src','-Itests','-ffp-contract=off','-DFELUCCA_TARGET_T2=1','-DFELUCCA_TARGET_T3=1','-DFELUCCA_NATIVE_LAB=1','-DCOFFEE_HOME_VISUALS=1','-fsanitize=address,undefined','-fno-sanitize-recover=all','tests/grainstorm_t3_ui_test.c','-lm','-o',str(d/'test')]
 q=subprocess.run(cmd,cwd=tree,capture_output=True,text=True);(d/'build.log').write_text(q.stdout+q.stderr);(d/'command.json').write_text(json.dumps(cmd));assert not q.returncode,q.stderr[-1500:]
 q=subprocess.run([d/'test',d],capture_output=True,text=True);(d/'run.log').write_text(q.stdout+q.stderr);assert not q.returncode,q.stderr;res[name]={'stdout':q.stdout,'images':{f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in d.glob('*.rgb565')}}
assert res['parent']==res['on'];(o/'results.json').write_text(json.dumps(res,indent=2));print('PASS: unchanged actual T3 diagnostic HOME output and precedence')
