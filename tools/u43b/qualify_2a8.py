#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Editor signature/brace experiment: host gates, no target claims."""
import argparse,pathlib,subprocess,json,hashlib,runpy,re
R=pathlib.Path(__file__).resolve().parents[2];P='9a969c19ff8f369a27bfc7fb068651c59f62f57e'
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);O=p.parse_args().out.resolve();assert not O.exists() and not O.is_relative_to(R);O.mkdir(parents=True)
def run(cmd,name):
 c=list(map(str,cmd));(O/(name+'.command.json')).write_text(json.dumps(c)+'\n');q=subprocess.run(c,cwd=R,text=True,capture_output=True,timeout=600)
 (O/(name+'.log')).write_text(q.stdout+q.stderr);assert not q.returncode,(name,q.stderr[-1500:]);return q.stdout.strip()
changed=subprocess.check_output(['git','diff',P,'--name-only','--','firmware','tools/size_fns.py','web','assets'],cwd=R,text=True).splitlines();assert changed==['firmware/src/editor.c'],changed
assert subprocess.check_output(['git','-C','firmware/engines','rev-parse','HEAD'],cwd=R,text=True).strip()=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
res={'scanner-tests':run(['python3','tests/test_u43b2a8_size.py'],'scanner')}
# Independently inspect all scanner-listed files; report without fixing others.
m=runpy.run_path(str(R/'tools/size_fns.py'));audit=[]
for file in m['SIZE_FILES']:
 t=(m['SRC']/file).read_text();clean=re.sub(r'/\*.*?\*/|//[^\n]*',' ',t,flags=re.S);found=set(m['definitions'](t))
 for x in m['DEF'].finditer(clean):
  i=x.end()-1;depth=0
  while i<len(clean):
   depth+={'(':1,')':-1}.get(clean[i],0);i+=1
   if not depth:break
  tail=clean[i:i+250];brace=tail.find('{');semi=tail.find(';')
  if brace>=0 and '#' in tail[:brace] and (semi<0 or brace<semi):audit.append({'file':file,'name':x.group(1),'detected_elsewhere':x.group(1) in found,'prefix':tail[:brace].strip()})
res['other-conditional-definitions']=audit
f=['cc','-O1','-g','-fno-builtin','-Werror=implicit-function-declaration','-Wno-int-to-pointer-cast','-Wno-pointer-to-int-cast','-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie','-fstack-usage','-Ibuild/gen','-Ifirmware/src']
for name,src in [('p33','tests/u43b2a7_p33_test.c'),('spi','tests/u43b2a6_checked_spi_test.c'),('containment','tests/u43b2a5_nor_containment_test.c'),('capacity','tests/u43b2a6_capacity_test.c'),('editor-stable','tests/editor_stable_test.c')]:
 run(f+[src,'-lm','-o',O/name],'build-'+name);res[name]=run([O/name],name)
for name,cmd in [('session-contract',['node','tools/u43b/test_sample_contract_2a7.mjs']),('old-contract',['node','tools/u43b/test_sample_contract_2a6.mjs']),('transfer',['node','tools/u43/test_transfer.mjs']),('browser-policy',['node','web/test_physical_connection.mjs']),('browser-parameters',['node','web/test_physical_parameters.mjs']),('browser-samples',['node','web/test_sample_laboratory.mjs']),('backup',['node','web/test_backup.mjs']),('persistence',['node','web/test_win_persistence.mjs'])]:res[name]=run(cmd,name)
res['loader']=run(['cc','-std=gnu11','-fno-builtin','-fsyntax-only','-Werror=implicit-function-declaration','-Wno-int-to-pointer-cast','-Wno-pointer-to-int-cast','-Ifirmware/hal','-Ifirmware/src','-Ibuild/gen','firmware/loader/loader.c'],'loader')
assert not runpy.run_path(str(R/'tools/build.py'))['mmio_check']()
# Parent overlay, unchanged inputs linked, ONLY editor.c materialized from parent.
B=O/'parent-view'
for sub in ['tests','firmware/src','firmware/hal']:
 (B/sub).mkdir(parents=True)
 for src in (R/sub).iterdir():
  if src.is_file():(B/sub/src.name).symlink_to(src)
for sub in ['firmware/engines','build']:
 (B/sub).parent.mkdir(parents=True,exist_ok=True);(B/sub).symlink_to(R/sub,target_is_directory=True)
q=B/'firmware/src/editor.c';q.unlink();q.write_bytes(subprocess.check_output(['git','show',P+':firmware/src/editor.c'],cwd=R))
owned=['-DFELUCCA_'+s+'=1' for s in ['GRAINSTORM_ALPHA','VOICE_LIFECYCLE','OWNERSHIP_SHADOW','STAGED_INPUT','OWNED_INPUT_TEST','OWNED_RELEASE_TEST','OWNERSHIP_LIFECYCLE_TEST']]
for profile,extra in [('off',[]),('owned',owned)]:
 sizes={}
 for label,tree in [('parent',B),('candidate',R)]:
  exe=O/(profile+'-'+label)
  run(['cc','-O1','-Werror=implicit-function-declaration','-ffile-prefix-map='+str(B)+'='+str(R),'-fstack-usage','-Ibuild/gen','-Ifirmware/src',*extra,tree/'tests/u43b_sample_gate_test.c','-lm','-o',exe],'build-'+exe.name)
  sizes[label]=run(['size','-A',exe],exe.name+'-sections')
  res[exe.name]=run([exe],exe.name)
  for sec in ['.text','.rodata','.data']:run(['objcopy','--dump-section',sec+'='+str(O/(exe.name+sec)),exe],exe.name+sec)
 for sec in ['.text','.rodata','.data']:assert (O/(profile+'-parent'+sec)).read_bytes()==(O/(profile+'-candidate'+sec)).read_bytes(),(profile,sec)
 getbss=lambda t:next(int(x.split()[1]) for x in t.splitlines() if x.startswith('.bss '))
 assert getbss(sizes['parent'])==getbss(sizes['candidate'])
run(['python3','tools/u43b/qualify_2a4.py','--out',O/'retained'],'retained')
res['retained']=json.loads((O/'retained/results.json').read_text())
res.update(status='PASS_HOST_EXPERIMENT_TARGET_PENDING',parent=P,production_change='brace placement only; both preprocess branches identical',scanner_change=False,default_off_and_owned_native_sections_identical=True,target_savings=None,new_runtime_state=0,pool_delta=0,target_ISR_reachability='Mandatory actual LLVM check in target experiment; source callers and synthetic exclusion checked locally',stack_frames={x.name:x.read_text() for x in O.glob('*.su')},source_hashes={x:hashlib.sha256((R/x).read_bytes()).hexdigest() for x in ['firmware/src/editor.c','tools/size_fns.py','tests/test_u43b2a8_size.py','tools/u43b/qualify_2a8.py']})
(O/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps({k:v for k,v in res.items() if k in ['status','p33','spi','containment','capacity','editor-stable']},indent=2))
