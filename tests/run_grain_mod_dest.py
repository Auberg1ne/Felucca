#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,subprocess,os,json,argparse,hashlib
root=pathlib.Path(__file__).resolve().parents[1];p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();out=a.out.resolve();out.mkdir(exist_ok=True,parents=True);os.chdir(root)
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
subprocess.run(f+['tests/grain_mod_dest_test.c','-lm','-o',str(out/'strict')],check=True);subprocess.run([str(out/'strict')],check=True)
subprocess.run(f+['tests/grain_mod_editor_test.c','-lm','-o',str(out/'editor')],check=True);subprocess.run([str(out/'editor')],check=True)
subprocess.run(['node','tests/grain_mod_browser_test.mjs'],check=True)
s=(root/'tests/granular_quality_test.c').read_text()
s=s.replace('  gr_part_t*g=gr_of(t);','''  if(getenv("MOD_DEST")){
   for(unsigned slot=0;slot<4;slot++)t->p[P_M1SRC+3*slot]=t->p[P_M1DST+3*slot]=t->p[P_M1AMT+3*slot]=0;
   t->p[P_GA]=t->p[P_GB]=64;t->p[P_GRC]=50;t->p[P_GRES]=64;t->p[P_GCUT]=-25;t->p[108]=64;t->p[109]=64;t->p[P_SPRD]=64;t->p[P_VOICE]=V_UNISON;
   t->mw=127;t->p[P_M1SRC]=MS_MODW;t->p[P_M1DST]=atoi(getenv("MOD_DEST"));t->p[P_M1AMT]=atoi(getenv("MOD_AMOUNT"));
  }
  gr_part_t*g=gr_of(t);''',1)
s=s.replace('trk_note_on(t,60+2*p,100)','trk_note_on(t,24+2*p,100)')
s=s.replace('  for(unsigned i=0;i<CTL*2;i++){audio_stats_push', '  if(getenv("MOD_DEST")){unsigned id=mod_param(atoi(getenv("MOD_DEST")));for(unsigned p=0;p<tracks;p++)REQUIRE(trk[p].p[id]==(id==P_GRC?50:64));}\n  for(unsigned i=0;i<CTL*2;i++){audio_stats_push')
(out/'audio.c').write_text(s)
subprocess.run(f+['-fno-sanitize=signed-integer-overflow,shift','-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1',str(out/'audio.c'),'-lm','-o',str(out/'audio')],check=True)
results=[]
def run(kind,d,amount):
 path=out/f'{kind}-{d}-{amount}.pcm';r=subprocess.run([str(out/'audio'),str(kind),'1',str(path)],env={**os.environ,'MOD_DEST':str(d),'MOD_AMOUNT':str(amount),'GRAIN_SOURCE':'13'},capture_output=True,text=True);assert not r.returncode,(r.stdout,r.stderr);v=json.loads(r.stdout);v.update(type=kind,destination=d,amount=amount,sha=hashlib.sha256(path.read_bytes()).hexdigest());results.append(v);return v
for kind in range(4):
 for d in range(23,30):
  base=run(kind,d,0)
  for amount in [-16,16]:
   v=run(kind,d,amount);assert v['sha']!=base['sha'],(kind,d,amount,'inaudible destination');assert v['rms']>0.1 and 0<v['peak']<=32767
   assert run(kind,d,amount)==v
(out/'results.json').write_text(json.dumps(results,indent=2)+'\n')
print('All7 new destinations x4 personalities x2 signs measurably different PCM, nonzero, deterministic; base restored each block',flush=True)

# Actual threaded CPU2 jobs with all seven appended destinations distributed over tracks/slots.
s=(root/'tests/dualcore_test.c').read_text().replace('    t->p[P_ITYPE] =', '    if(e==ENGI_GRAIN){t->mw=100;for(unsigned j=0;j<4;j++){t->p[P_M1SRC+3*j]=MS_MODW;t->p[P_M1DST+3*j]=23+(k+j)%7;t->p[P_M1AMT+3*j]=16;}}\n    t->p[P_ITYPE] =',1)
(out/'cpu2.c').write_text(s)
subprocess.run(f+['-fno-sanitize=signed-integer-overflow,shift','-DFELUCCA_GRAIN_ONLY=0',str(out/'cpu2.c'),'-lm','-pthread','-o',str(out/'cpu2')],check=True)
subprocess.run([str(out/'cpu2')],env={**os.environ,'SCENE':'GRAIN'},check=True)
