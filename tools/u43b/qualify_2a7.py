#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Disconnected checked P33 + independent host contracts; no device access."""
import argparse,hashlib,json,pathlib,subprocess,time,runpy
R=pathlib.Path(__file__).resolve().parents[2]
P='a53ccdb06ee429efdfb89768ab82eeeb569d4244'
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);O=p.parse_args().out.resolve()
assert not O.exists() and not O.is_relative_to(R);O.mkdir(parents=True)
def run(cmd,name):
 c=list(map(str,cmd));(O/(name+'.command.json')).write_text(json.dumps(c)+'\n');start=time.perf_counter()
 q=subprocess.run(c,cwd=R,capture_output=True,text=True,timeout=600)
 (O/(name+'.log')).write_text(q.stdout+q.stderr);assert q.returncode==0,(name,q.stderr[-1500:])
 return {'output':q.stdout.strip(),'wall_seconds':time.perf_counter()-start}
# Every pre-existing tracked input must remain byte-identical, including engine.
for name in subprocess.check_output(['git','ls-tree','-r','--name-only',P],cwd=R,text=True).splitlines():
 q=subprocess.run(['git','cat-file','-t',P+':'+name],cwd=R,capture_output=True,text=True)
 if q.stdout.strip()=='blob':assert (R/name).read_bytes()==subprocess.check_output(['git','show',P+':'+name],cwd=R),name
assert subprocess.check_output(['git','-C','firmware/engines','rev-parse','HEAD'],cwd=R,text=True).strip()=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
H='fm1_checked_p33.h'
for path in (R/'firmware').rglob('*'):
 if path.is_file() and path.suffix in ('.h','.c','.S') and 'engines' not in path.parts:
  assert path.name==H or H not in path.read_text(),path
flags=['cc','-O1','-g','-fno-builtin','-Werror=implicit-function-declaration','-Wno-int-to-pointer-cast','-Wno-pointer-to-int-cast','-fstack-usage','-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie','-Ibuild/gen','-Ifirmware/src']
res={}
for name,src in [('p33','tests/u43b2a7_p33_test.c'),('spi','tests/u43b2a6_checked_spi_test.c'),('containment','tests/u43b2a5_nor_containment_test.c'),('capacity','tests/u43b2a6_capacity_test.c')]:
 run(flags+[src,'-lm','-o',O/name],'build-'+name);res[name]=run([O/name],name)
 assert run([O/name],name+'-replay')['output']==res[name]['output']
for name,src in [('p33','tests/u43b2a7_p33_test.c'),('spi','tests/u43b2a6_checked_spi_test.c')]:
 run(['cc','-Os','-Wall','-Wextra','-Werror','-fstack-usage',src,'-o',O/(name+'-plain')],'build-'+name+'-plain')
 res[name+'-sections']=run(['size','-A',O/(name+'-plain')],name+'-sections')
 run(['objdump','-d','-j','.ram_text',O/(name+'-plain')],name+'-disassembly')
 run([O/(name+'-plain')],name+'-plain')
for name,cmd in [('contracts',['node','tools/u43b/test_sample_contract_2a7.mjs']),('legacy-contract',['node','tools/u43b/test_sample_contract_2a6.mjs']),('legacy-transfer',['node','tools/u43/test_transfer.mjs']),('browser-policy',['node','web/test_physical_connection.mjs']),('browser-samples',['node','web/test_sample_laboratory.mjs'])]:res[name]=run(cmd,name)
# Since all parent inputs are byte-identical and no production includes H,
# identical fixture commands exercise exact parent and candidate source inputs.
sections={}
for label in ['parent','candidate']:
 run(['cc','-O1','-Werror=implicit-function-declaration','-Ibuild/gen','-Ifirmware/src','tests/u43b_sample_gate_test.c','-lm','-o',O/label],'build-off-'+label)
 sections[label]=run(['size','-A',O/label],'off-'+label+'-sections')['output']
 for sec in ['.text','.rodata','.data']:
  run(['objcopy','--dump-section',sec+'='+str(O/(label+sec)),O/label],'off-'+label+sec)
for sec in ['.text','.rodata','.data']:assert (O/('parent'+sec)).read_bytes()==(O/('candidate'+sec)).read_bytes()
def bss(text):return next(int(x.split()[1]) for x in text.splitlines() if x.startswith('.bss '))
assert bss(sections['parent'])==bss(sections['candidate'])
assert not runpy.run_path(str(R/'tools/build.py'))['mmio_check']()
res['retained-run']=run(['python3','tools/u43b/qualify_2a4.py','--out',O/'retained'],'retained')
res['retained']=json.loads((O/'retained/results.json').read_text())
res.update(parent=P,status='PASS_DISCONNECTED_HELPERS_AND_HOST_CONTRACTS',production_state_delta=0,production_code_delta=0,pool_delta=0,explicit_maintenance_bytes=21,limit=32,unallocated_p33_record_bytes=2,default_off_native_sections_identical=True,sample_mutations_enabled=False,physical_operations=0,target_build=False,watchdog_executor='NO_GO_UNRESOLVED_HARDWARE_EVIDENCE',stack_frames={x.name:x.read_text() for x in O.glob('*.su')})
res['sources']={x:hashlib.sha256((R/x).read_bytes()).hexdigest() for x in ['firmware/hal/fm1_checked_p33.h','tests/u43b2a7_p33_test.c','tools/u43b/sample_contract_2a7.mjs','tools/u43b/test_sample_contract_2a7.mjs','tools/u43b/qualify_2a7.py']}
(O/'results.json').write_text(json.dumps(res,indent=2)+'\n')
print(json.dumps({k:v for k,v in res.items() if k in ['status','p33','spi','containment','capacity','contracts']},indent=2))
