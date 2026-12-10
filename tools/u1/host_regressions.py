#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run existing U1 host gates, preserve every exit/log, and never repair inherited failures.
Two independent suites at a time; each existing suite retains its own sanitizer policy.
"""
import argparse,concurrent.futures,hashlib,json,pathlib,subprocess,time
ROOT=pathlib.Path(__file__).resolve().parents[2]
def run_job(job,out):
 name,commands=job;folder=out/name;folder.mkdir();results=[];start=time.monotonic()
 for n,cmd in enumerate(commands):
  log=folder/(str(n)+'.log');(folder/(str(n)+'-command.json')).write_text(json.dumps(list(map(str,cmd)))+'\n')
  try:
   with log.open('w') as stream:q=subprocess.run(list(map(str,cmd)),cwd=ROOT,stdout=stream,stderr=subprocess.STDOUT,timeout=1800)
   code=q.returncode
  except subprocess.TimeoutExpired:code=124
  results.append({'command':list(map(str,cmd)),'exit':code,'log':str(log),'sha256':hashlib.sha256(log.read_bytes()).hexdigest()})
  if code:break
 result={'name':name,'status':'PASS' if all(x['exit']==0 for x in results) else 'REVIEW_FAILURE','seconds':round(time.monotonic()-start,3),'steps':results};(folder/'result.json').write_text(json.dumps(result,indent=2)+'\n');print(name,result['status'],flush=True);return result

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();out=a.out.resolve();assert not out.exists() and not out.is_relative_to(ROOT);out.mkdir(parents=True)
 jobs=[]
 for name,script,args in [('runtime','run_grainstorm_sequence.py',[]),('sequence-ui','run_grainstorm_sequence_ui.py',[]),('cpu2','run_grainstorm_sequence_cpu2.py',[]),('cpu2-midpoint','run_grainstorm_sequence_cpu2.py',['--midpoint']),('existing-t1-t2-t3-filter','run_grainstorm_hold_regressions.py',[]),('matrix','run_grain_mod_dest.py',[]),('frozen-historical','run_granular_quality.py',['--sanitize'])]:
  if (ROOT/'tests'/script).exists():jobs.append((name,[['python3','tests/'+script,*args,'--out',out/(name+'-raw')]]))
 for name,script in [('web-protocol','web/test_web.mjs'),('web-backup','web/test_backup.mjs')]:jobs.append((name,[['node',script]]))
 for name in ['grc_model_standalone','grc_win_compat_test','grc_persistence_test','grc_backup_safety_test','preset_bank_ownership_test','grc_editor_test','grain_win_persistence_test','grain_only_persistence_test','sample_delete_test','sample_order_test','factory_sample_test','persistence_test','backup_test','insert_test','mod_filter_smoothing_test','cloud_width_test']:
  path=ROOT/'tests'/(name+'.c')
  if not path.exists():continue
  exe=out/(name+'-exe');cmd=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all',path,'-lm','-o',exe];jobs.append((name,[cmd,[exe]]))
 fixtures={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in (ROOT/'tests/fixtures').rglob('*') if f.is_file()}
 with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:records=list(pool.map(lambda j:run_job(j,out),jobs))
 if next(x for x in records if x['name']=='sequence-ui')['status']=='PASS':records.append(run_job(('navigation',[["python3","tools/u1/navigation.py","--ui-evidence",out/'sequence-ui-raw',"--out",out/'navigation-raw']]),out))
 assert fixtures=={f:hashlib.sha256((ROOT/f).read_bytes()).hexdigest() for f in fixtures},'historical fixture modified'
 result={'kind':'host evidence only; not target fit/timing','records':records,'passes':sum(x['status']=='PASS' for x in records),'review_failures':sum(x['status']!='PASS' for x in records),'fixture_files_unchanged':len(fixtures),'sanitizer_policy':'direct tests strict ASan/UBSan; existing suites retain their published policies; no new exclusions'};(out/'results.json').write_text(json.dumps(result,indent=2)+'\n');return 0 if not result['review_failures'] else 1
if __name__=='__main__':raise SystemExit(main())
