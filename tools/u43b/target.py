#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Reuse U3.2 pinned collector. This checkpoint has NO working maintenance lease."""
import importlib.util,pathlib,sys,json
ROOT=pathlib.Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('u32_target',ROOT/'tools/u32/target.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
m.BASE='da8cea150593cacb5a7e7449becb43d2be0074bc';m.ALLOWED={'firmware/src/editor.c'}
PINS={'--compiler-sha256':'c45189ee624de0430deb0db02e6dce171fb5538e7fe323e3964dc8ac6236240f','--linker-sha256':'fd61aff15616bb6f6b58fd2e9ede7af741c7bf05facb3e0cb3d3c9817c268fd9','--sdk-commit':'d179b4484759423312073f5fbb232501aa491047'}
if __name__=='__main__':
 for key,value in PINS.items():
  if key in sys.argv:
   if sys.argv[sys.argv.index(key)+1]!=value:raise SystemExit('Unapproved dependency pin: '+key)
  elif '--help' not in sys.argv:sys.argv.extend([key,value])
 code=m.main()
 if '--out' in sys.argv:
  out=pathlib.Path(sys.argv[sys.argv.index('--out')+1]);files={p.name:p.read_text(errors='replace') for p in out.glob('*') if p.name in ['symbols.log','disassembly.log','sections.log','target-build.log']}
  result={'maintenance':'DENY_ALL_NO_SUCCESSFUL_LEASE','targetQualified':False,'pinValues':PINS,'U32baseline':{'OTA0':{'application':524788,'ram':53336,'pool':333096},'OTA1':{'application':548400,'ram':55848,'pool':337552}},'requiredReview':['complete section/load and RAM/POOL report','existing RAM/C1 validator output','CPU2 wait/barrier and XIP-off disassembly','no acquisition or active fence exists in this checkpoint','link success is not maintenance or physical qualification']}
  if (out/'result.json').exists():
   build=json.loads((out/'result.json').read_text());app=build.get('application_bytes');ota=sys.argv[sys.argv.index('--ota')+1]
   if app is not None:result['applicationDelta']=app-result['U32baseline']['OTA'+ota]['application'];assert result['applicationDelta']<=8192
  (out/'maintenance-review.json').write_text(json.dumps(result,indent=2)+'\n')
  terms=('ed_handle','ed_smp','ed_service','fm1_cpu1','fm1_c1','fl_prog','fl_erase','fm1_alnk0_irq')
  (out/'maintenance-symbol-index.txt').write_text(''.join(f'{name}:{i}: {line}\n' for name,text in files.items() for i,line in enumerate(text.splitlines(),1) if any(s in line for s in terms)))
 raise SystemExit(code)
