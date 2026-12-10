#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the existing A4.2 four-page ALPHA-only navigation/editor profile on P5.3 source.
Does not rerun A4.2's obsolete exact-parent comparison or fabricate an older checkout.
"""
import argparse,pathlib,json,subprocess
p=argparse.ArgumentParser();p.add_argument('--ui-evidence',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[2];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
command=json.loads((a.ui_evidence/'build-command.json').read_text());assert 'tests/grainstorm_sequence_ui_test.c' in command
command=[x for x in command if not str(x).startswith('-DFELUCCA_GRAINSTORM_') or x=='-DFELUCCA_GRAINSTORM_ALPHA=1']
command[command.index('tests/grainstorm_sequence_ui_test.c')]='tests/grainstorm_a42_test.c';command[-1]=str(o/'navigation');res={'profile':'historical ALPHA-only four-page UI; complete P5.3 navigation is tested by run_grainstorm_sequence_ui.py'}
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd)))+'\n');assert q.returncode==0,(name,q.stderr[-1500:]);return q.stdout
run(command,'build');(o/'screens').mkdir();res['navigation']=run([o/'navigation',o/'screens'],'navigation');assert run([o/'navigation',o/'screens'],'replay')==res['navigation']
cmd=command[:];cmd[cmd.index('tests/grainstorm_a42_test.c')]='tests/grainstorm_a42_editor_test.c';cmd[-1]=str(o/'editor');run(cmd,'editor-build');res['editor']=run([o/'editor'],'editor');(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps(res,indent=2))
