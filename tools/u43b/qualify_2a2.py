#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused foreground rendezvous checks. No target build or operational lease."""
import argparse,pathlib,json,subprocess
R=pathlib.Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();O=a.out.resolve();assert not O.exists() and not O.is_relative_to(R);O.mkdir(parents=True)
def run(cmd,name):
 c=list(map(str,cmd));(O/(name+'.command.json')).write_text(json.dumps(c)+'\n');q=subprocess.run(c,cwd=R,capture_output=True,text=True,timeout=240);(O/(name+'.log')).write_text(q.stdout+q.stderr);assert not q.returncode,(name,q.stderr[-1500:]);return q.stdout.strip()
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-fno-sanitize-recover=all','-fsanitize=address,undefined','-no-pie','-fstack-usage','-Ibuild/gen','-Ifirmware/src']
owned=['-DFELUCCA_'+s+'=1' for s in ['GRAINSTORM_ALPHA','VOICE_LIFECYCLE','OWNERSHIP_SHADOW','STAGED_INPUT','OWNED_INPUT_TEST','OWNED_RELEASE_TEST','OWNERSHIP_LIFECYCLE_TEST']]
results={}
for name,src,extra,args in [('storage','tests/u43b2a2_storage_test.c',[],[]),('joined','tests/u43b2a_maintenance_test.c',['-pthread','-DFELUCCA_GRAINSTORM_HOLD=1'],[]),('gate','tests/u43b_sample_gate_test.c',[],[]),('ownership','tests/ownership_lifecycle_test.c',[],['pure'])]:
 run(f+owned+extra+[src,'-lm','-o',O/name],'build-'+name)
 x=run([O/name]+args,name);assert x==run([O/name]+args,name+'-repeat');results[name]=x
# Verify the actual target outer envelope includes every main-loop mutation
# surface and the inner pacing loop. This is source evidence, not FM1 execution.
s=(R/'firmware/src/main.c').read_text();start=s.index('    FSR_ARM();');begin=s.index('        if (!FSR_ENTER())',start);end=s.index('        FSR_LEAVE(0);',begin)
for call in ['ed_service();','ota_service();','ota_session();','cdc_task();','ui_input();','settings_poll();','autosave_poll();']:
 assert call in s[begin:end],call
assert s.index('autosave_boot(boot_clean);')<start<begin<end
results.update(status='PASS_STORAGE_RENDEZVOUS_HOST_ONLY',explicitMaintenanceBytes=8,sampleFlashLease=False,targetRun=False,outerEnvelope='source-checked; target execution outstanding')
(O/'results.json').write_text(json.dumps(results,indent=2)+'\n');print(json.dumps(results,indent=2))
