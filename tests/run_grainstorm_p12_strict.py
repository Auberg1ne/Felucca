#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Strict UI-only sanitizer probe; no legacy DSP arithmetic exclusions."""
import argparse,pathlib,subprocess,json,hashlib
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
flags=['cc','-O1','-g','-Wall','-Wextra','-Wno-unused-variable','-Wno-unused-function','-Wno-implicit-function-declaration','-Ibuild/gen','-Ifirmware/src','-Itests','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-fsanitize=address,undefined','-fno-sanitize-recover=all','tests/grainstorm_p12_draw_strict.c','-lm','-o',str(o/'strict')]
for name,cmd in [('build',flags),('strict',[str(o/'strict')])]:
 q=subprocess.run(cmd,cwd=r,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(cmd));assert not q.returncode,(name,q.stderr[-3000:])
res={'result':(o/'strict.log').read_text(),'flags':flags,'source_sha256':hashlib.sha256((r/'tests/grainstorm_p12_draw_strict.c').read_bytes()).hexdigest()};(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(res['result'])
