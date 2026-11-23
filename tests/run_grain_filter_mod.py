#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,subprocess,os,json,argparse,hashlib
root=pathlib.Path(__file__).resolve().parents[1];p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();out=a.out.resolve();out.mkdir(exist_ok=True,parents=True);os.chdir(root)
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
for test in ['grain_filter_mod_test','grain_filter_transition_test','grain_filter_response_test']:
 subprocess.run(f+[f'tests/{test}.c','-lm','-o',str(out/test)],check=True);subprocess.run([str(out/test)],check=True)
subprocess.run(['node','tests/grain_mod_browser_test.mjs'],check=True)
s=(root/'tests/granular_quality_test.c').read_text().replace('  gr_part_t*g=gr_of(t);','''  for(unsigned j=0;j<4;j++)t->p[P_M1SRC+3*j]=t->p[P_M1DST+3*j]=t->p[P_M1AMT+3*j]=0;
  t->p[P_GRC]=0;t->p[P_GCUT]=atoi(getenv("FILTER_BASE"));t->p[P_GRES]=64;t->mw=127;
  t->p[P_M1SRC]=MS_MODW;t->p[P_M1DST]=atoi(getenv("FILTER_DST"));t->p[P_M1AMT]=atoi(getenv("FILTER_AMOUNT"));
  gr_part_t*g=gr_of(t);''',1)
s=s.replace('  for(unsigned i=0;i<CTL*2;i++){audio_stats_push','  REQUIRE(TSEL->p[P_GCUT]==atoi(getenv("FILTER_BASE")) && TSEL->p[P_GRES]==64);\n  for(unsigned i=0;i<CTL*2;i++){audio_stats_push')
(out/'audio.c').write_text(s)
subprocess.run(f+['-fno-sanitize=signed-integer-overflow,shift','-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1',str(out/'audio.c'),'-lm','-o',str(out/'audio')],check=True)
rows=[]
def render(type,d,base,amt):
 path=out/f'{type}-{d}-{base}-{amt}.pcm';r=subprocess.run([str(out/'audio'),str(type),'1',str(path)],env={**os.environ,'FILTER_BASE':str(base),'FILTER_DST':str(d),'FILTER_AMOUNT':str(amt),'GRAIN_SOURCE':'13'},text=True,capture_output=True);assert not r.returncode,(r.stdout,r.stderr);v=json.loads(r.stdout);v.update(type=type,d=d,base=base,amt=amt,sha=hashlib.sha256(path.read_bytes()).hexdigest());assert v['rms']>.1 and 0<v['peak']<=32767;rows.append(v);return v
for type in range(4):
 for d in [2,26]:
  for base in [-25,0,25]:
   neutral=render(type,d,base,0)
   for amt in [-16,16]:
    v=render(type,d,base,amt);assert render(type,d,base,amt)==v
    if d==26 and base==0:assert v['sha']==neutral['sha'],'resonance must not alter fresh dry bypass'
    else:assert v['sha']!=neutral['sha'],(type,d,base,amt)
  for amt in [-64,63]:render(type,d,-25,amt)
(out/'results.json').write_text(json.dumps(rows,indent=2)+'\n')
print('Filter matrix audio: four personalities, both signs/paths, exact fresh-zero resonance bypass, extreme resonance, deterministic nonzero output and saved-base invariance passed')
