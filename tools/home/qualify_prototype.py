#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,argparse,subprocess,re,json,hashlib
R=pathlib.Path(__file__).resolve().parents[2];P='9a969c19ff8f369a27bfc7fb068651c59f62f57e'
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);O=p.parse_args().out.resolve();assert not O.exists() and not O.is_relative_to(R);O.mkdir(parents=True)
def run(cmd,name,probe=False):
 c=list(map(str,cmd));(O/(name+'.command.json')).write_text(json.dumps(c)+'\n');q=subprocess.run(c,cwd=R,capture_output=True,text=True,timeout=600);(O/(name+'.log')).write_text(q.stdout+q.stderr)
 if probe:
  errors=re.findall(r"error: implicit declaration of function [‘']([^’']+)",q.stderr)
  assert q.returncode and sorted(errors)==['graph_fm6','graph_wheel'],(name,q.stderr[-2500:])
 else:assert not q.returncode,(name,q.stderr[-2500:])
 return q.stdout.strip()
# Read-only parent overlay; no existing worktree is edited.
B=O/'parent-view'
for sub in ['tests','firmware/src','firmware/hal']:
 (B/sub).mkdir(parents=True)
 for src in (R/sub).iterdir():
  if src.is_file():(B/sub/src.name).symlink_to(src)
for sub in ['firmware/engines','build','assets']:
 (B/sub).parent.mkdir(parents=True,exist_ok=True);(B/sub).symlink_to(R/sub,target_is_directory=True)
for rel in ['firmware/src/home_scientists.c','firmware/src/ui_draw.c','firmware/src/ui_menu.c']:
 q=B/rel;q.unlink();q.write_bytes(subprocess.check_output(['git','show',P+':'+rel],cwd=R))
features=['ALPHA','HOLD','RELEASE','COUNTERPOINT','CONDUCTOR','MOTION','CHAOS','SPACE','CONDUCTING','MEMORY','MORPH','SEQUENCE']
owned=['VOICE_LIFECYCLE','OWNERSHIP_SHADOW','STAGED_INPUT','OWNED_INPUT_TEST','OWNED_RELEASE_TEST','OWNERSHIP_LIFECYCLE_TEST']
flags=['cc','-O1','-g','-fstack-usage','-fno-sanitize-recover=all','-fsanitize=address,undefined','-no-pie','-Werror=implicit-function-declaration','-Wno-int-to-pointer-cast','-Wno-pointer-to-int-cast','-Ibuild/gen','-Ifirmware/src','-DCOFFEE_HOME_VISUALS=1','-DFELUCCA_NATIVE_LAB=1','-DFELUCCA_TARGET_T2=1','-DFELUCCA_TARGET_T3=1']+['-DFELUCCA_GRAINSTORM_'+x+'=1' for x in features]+['-DFELUCCA_'+x+'=1' for x in owned]
results={}
for label,root,gate in [('parent',B,0),('off',R,0),('on',R,1)]:
 d=O/label;d.mkdir();fixture=d/'ui-prefix.c'
 text=(root/'tests/ui_test.c').read_text().split('static int test_sound_loads(',1)[0]
 text=re.sub(r'#include "([^"]+)"',lambda m:'#include "'+str(root/'tests'/m.group(1))+'"' if (root/'tests'/m.group(1)).exists() else m.group(0),text)
 fixture.write_text('#line 1 "'+str(R/'tests/ui_test.c')+'"\n'+text)
 f=flags+['-DFELUCCA_SCIENTIST_HOME='+str(gate),'-DHOME_PROTO_FIXTURE="'+str(fixture)+'"','tests/scientist_home_prototype_test.c','-lm','-o',d/'test']
 run(f+['-fsyntax-only'],label+'-inherited-warning-probe',probe=True)
 f=[('-Wno-error=implicit-function-declaration' if x=='-Werror=implicit-function-declaration' else x) for x in f]
 run(f,label+'-build');results[label]=run([d/'test',d],label+'-run')
 # Plain resource evidence; instrumented sizes are not target estimates.
 plain=[x for x in f if not str(x).startswith(('-fsanitize','-fno-sanitize','-g','-O'))];plain.insert(1,'-Os');plain.insert(2,'-DHOME_PROTO_RESOURCE=1');plain[-1]=d/'plain';run(plain,label+'-plain-build')
 results[label+'-sections']=run(['size','-A',d/'plain'],label+'-sections')
 for sec in ['.text','.rodata','.data']:run(['objcopy','--dump-section',sec+'='+str(d/sec[1:]),d/'plain'],label+'-'+sec[1:])
for sec in ['text','rodata','data']:assert (O/'parent'/sec).read_bytes()==(O/'off'/sec).read_bytes(),sec
getbss=lambda t:next(int(x.split()[1]) for x in t.splitlines() if x.startswith('.bss '))
assert getbss(results['parent-sections'])==getbss(results['off-sections'])
assert (O/'parent/idle.rgb565').read_bytes()==(O/'off/idle.rgb565').read_bytes()
results.update(status='PASS_HOST_VISUAL_PROTOTYPE_ONLY',parent=P,target_resource_cost='NOT MEASURED',default_off_native_sections_identical=True,inherited_diagnostics=['graph_wheel','graph_fm6'],sanitizer_exclusions=[],activity='Injected per-channel publication values; actual renderer, not actual FM1 audio',sprites_unchanged=hashlib.sha256((R/'assets/home-scientists/home_sprites.h').read_bytes()).hexdigest())
(O/'results.json').write_text(json.dumps(results,indent=2)+'\n');print(json.dumps({x:results[x] for x in ['parent','off','on','status']},indent=2))
