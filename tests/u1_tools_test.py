#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""U1 build/mapping helpers only. No target, runtime or persisted layout is changed."""
import importlib.util,json,pathlib,subprocess,tempfile,os
r=pathlib.Path(__file__).resolve().parents[1];s=importlib.util.spec_from_file_location('u1',r/'tools/u1/qualify.py');q=importlib.util.module_from_spec(s);s.loader.exec_module(q);checks=0
a=q.profile('0');b=q.profile('1');assert {k for k in a if a[k]!=b[k]}=={'FELUCCA_OTA'};checks+=1
assert len(q.FEATURES)==12 and all(a['FELUCCA_GRAINSTORM_'+x]=='1' for x in q.FEATURES);checks+=1
for k,v in {'FELUCCA_SLICE':'0','FELUCCA_ICONS':'0','FELUCCA_CDC':'0','FELUCCA_UAC':'0','FELUCCA_CPU2':'1','FELUCCA_FLASH':'1','FELUCCA_FACTORY_22K':'1','FELUCCA_BOOT_ART':'1','FELUCCA_HOME_ART':'1','FELUCCA_TARGET_T2':'1','FELUCCA_TARGET_T3':'1'}.items():assert a[k]==v;checks+=1
for value in ['2','-1','1; echo bad','both','']:
 try:q.profile(value);raise AssertionError('invalid profile accepted')
 except ValueError:checks+=1
m=json.loads((r/'docs/qualification/u1/native-map.json').read_text());assert m['concept_count']==128 and len({c['concept'] for c in m['concepts']})==128;checks+=1
valid={'immediately_reusable_existing_renderer','safe_visual_adaptation','requires_new_native_rendering_logic','requires_target_resource_qualification','illustrative_only'}
for c in m['concepts']:
 assert set(c['classifications'])<=valid and not c['firmware_changed_in_U1'];assert c['renderer']['symbol'] in (r/c['renderer']['file']).read_text();checks+=2
# Exact production and contract source identity, including DSP, assets, transports and compiler policy.
assert not subprocess.check_output(['git','diff',q.BASE,'--','firmware','assets','web','build.sh','build_coffee_grains.sh','tools/build.py','tools/size_fns.py','tools/gen_samples.py'],cwd=r);checks+=1
assert q.identity()['engine']==q.ENGINE;checks+=1
# Verify existing builder dependency expansion; no new runtime flags invented.
for ota in ['0','1']:
 env={k:v for k,v in os.environ.items() if not k.startswith('FELUCCA_')};env.update(q.profile(ota));p=subprocess.run(['python3','-c','import runpy,json;print(json.dumps(runpy.run_path("tools/build.py")["CFLAGS"]))'],cwd=r,env=env,capture_output=True,text=True);assert p.returncode==0;flags=json.loads(p.stdout)
 for name in ['FELUCCA_VOICE_LIFECYCLE','FELUCCA_OWNERSHIP_SHADOW','FELUCCA_STAGED_INPUT','FELUCCA_OWNED_INPUT_TEST','FELUCCA_OWNED_RELEASE_TEST','FELUCCA_OWNERSHIP_LIFECYCLE_TEST']:
  assert '-D'+name+'=1' in flags;checks+=1
print(json.dumps({'status':'PASS','checks':checks,'production_files_changed':False,'target_binary_tested':False,'mapping_entries':128}))
