#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Bounded T3 host qualification. No target build/installation or Git mutation."""
import argparse,hashlib,importlib.util,json,os,pathlib,re,subprocess
p=argparse.ArgumentParser();p.add_argument('--parent-tree',type=pathlib.Path,required=True)
p.add_argument('--t2-results',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True)
a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve()
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='b550552a04a639b5389a12fb2b5ff6a814cc9774'
assert not subprocess.check_output(['git','status','--porcelain'],cwd=b)
assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def run(cmd,name,cwd=r,strict=True):
    q=subprocess.run(cmd,cwd=cwd,capture_output=True,text=True,timeout=600)
    (o/(name+'.log')).write_text(q.stdout+q.stderr)
    (o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))))
    if strict:assert q.returncode==0,(name,q.returncode,q.stderr[-3000:])
    return q
src=[*sorted((r/'firmware').glob('hal/fm1_t3.h')),*sorted((r/'firmware').glob('src/grainstorm_t3*')),
 r/'firmware/src/felucca.c',r/'firmware/src/audio.c',r/'firmware/src/main.c',r/'firmware/src/ui_draw.c',r/'tools/build.py',
 *sorted((r/'tests').glob('grainstorm_t3*.c')),pathlib.Path(__file__).resolve()]
frozen={str(f.relative_to(r)):sha(f) for f in src}
previous=json.loads((a.t2_results/'results.json').read_text())
assert previous['inputs']=={n:sha(r/n) for n in previous['inputs']}
assert len(previous['pcm_pairs'])==96
res={'parent':'b550552a04a639b5389a12fb2b5ff6a814cc9774','t2':previous,'inputs':frozen,
 'compiler':subprocess.check_output(['cc','--version'],text=True).splitlines()[0]}
spec=importlib.util.spec_from_file_location('t3_builder',r/'tools/build.py');builder=importlib.util.module_from_spec(spec);spec.loader.exec_module(builder)
assert not builder.mmio_check();res['mmio']='PASS actual builder'
strict=['cc','-O1','-g','-Wall','-Wextra','-Werror','-Wno-unused-variable','-Wno-unused-function',
 '-fsanitize=address,undefined','-fno-sanitize-recover=all']
for n in ['snapshot','capture']:
    exe=o/n
    run(strict+['-pthread',str(r/f'tests/grainstorm_t3_{n}_test.c'),'-o',str(exe)],n+'-build')
    q=run([str(exe)],n);res[n]=q.stdout
    if n=='snapshot':assert run([str(exe)],n+'-repeat').stdout==q.stdout
# Exercise the actual audio.c T3 hook: snapshot publication occurs only after
# the T2 update, cannot overwrite an unread payload, and carries measured FAIL.
s=(r/'tests/grainstorm_t2_audio_test.c').read_text()
s=s.replace('"../firmware/hal/fm1_t2.h"','"'+str(r/'firmware/hal/fm1_t2.h')+'"')
s=s.replace('"../firmware/src/audio.c"','"'+str(r/'firmware/src/audio.c')+'"')
s=s.replace('int main(void)','int t3_irq_reference(void)')
pos=s.rfind('}');s=s[:pos]+'    return 0;\n'+s[pos:]
prefix='#define FELUCCA_TARGET_T2 1\n#define FELUCCA_TARGET_T3 1\n#include "'+str(r/'firmware/hal/fm1_t3.h')+'"\nstatic uint32_t fm1_ms;\n'
s=prefix+s+'\n#include "'+str(r/'firmware/src/grainstorm_t3.c')+'"\n'+r"""
int main(void){
 fm1_t3_foreground(0);assert(!t3_irq_reference());
 assert(fm1_t3_mailbox.ready && fm1_t3_mailbox.packet.timing.samples==1);
 assert(fm1_t3_mailbox.packet.timing.inclusive_last==563);
 assert(fm1_t2.samples==4 && fm1_t2.measured_overruns==3);
 fm1_t3_foreground(500);assert(fm1_t3_view.packet.timing.samples==1);
 fm1_t3_capture(501);fm1_t3_foreground(1000);
 assert(fm1_t3_view.packet.timing.samples==4 && fm1_t3_view.packet.timing.measured_overruns==3);
 assert(!fm1_t3_view.packet.timing.calibration_valid && !fm1_t3_view.packet.c1_available);
 puts("T3 actual IRQ hook/publication ordering/coalescence/measured FAIL PASS");
 return 0;
}
"""
(o/'irq.c').write_text(s)
run(strict+[str(o/'irq.c'),'-o',str(o/'irq')],'irq-build')
res['actual_irq_hook']=run([str(o/'irq')],'irq').stdout

# Race detector is supplemental: report environmental failures, never hide races.
exe=o/'snapshot-tsan'
run(['cc','-O1','-g','-fsanitize=thread','-pthread','tests/grainstorm_t3_snapshot_test.c','-o',str(exe)],'tsan-build')
q=run([str(exe)],'tsan',strict=False)
if q.returncode and ('unexpected memory mapping' in q.stderr or 'personality' in q.stderr):res['tsan']='UNAVAILABLE: '+q.stderr.strip()
else:assert q.returncode==0,q.stderr;res['tsan']='PASS'
inc=['-Ibuild/gen','-Ifirmware/src','-Itests','-ffp-contract=off','-Wno-implicit-function-declaration']
exe=o/'ui';shots=o/'pixels';shots.mkdir()
run(['cc','-O1','-g','-w',*inc,'-DFELUCCA_TARGET_T2=1','-DFELUCCA_TARGET_T3=1',
 '-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all',
 'tests/grainstorm_t3_ui_test.c','-lm','-o',str(exe)],'ui-build')
res['ui']=run([str(exe),str(shots)],'ui').stdout
res['pixels']={f.name:sha(f) for f in sorted(shots.glob('*.rgb565'))};assert len(res['pixels'])==15
# Exact default-off matched UI executable section bytes/BSS sizes and image.
res['resources']={}
for name,tree,flag in [('parent',b,0),('off',r,0),('on',r,1)]:
    exe=o/('ui-'+name)
    run(['cc','-Os','-g','-w',*inc,'-fstack-usage','-DFELUCCA_TARGET_T2=1','-DFELUCCA_TARGET_T3='+str(flag),
      '-DT3_UI_SOURCE="'+str(tree/'tests/ui_test.c')+'"','tests/grainstorm_t3_ui_bench.c','-lm','-o',str(exe)],'native-ui-build-'+name)
    d={'sections':{},'blobs':{}}
    for line in subprocess.check_output(['size','-A',str(exe)],text=True).splitlines():
        x=line.split()
        if len(x)>1 and x[0] in ['.text','.rodata','.data','.bss']:d['sections'][x[0]]=int(x[1])
    for sec in ['.text','.rodata','.data']:
        f=o/(name+sec+'.bin');subprocess.run(['objcopy','-O','binary','--only-section='+sec,str(exe),str(f)],check=True);d['blobs'][sec]=sha(f)
    res['resources'][name]=d;res['resources'][name]['timing']=run([str(exe)],'native-ui-'+name).stdout
assert all(res['resources']['parent'][k]==res['resources']['off'][k] for k in ['sections','blobs'])
# Complete firmware C TU with target asm retained as text: compare two T2 modes
# while T3 is off. No target code is executed by the host compiler.
res['full_off_codegen']={}
for t2 in [0,1]:
    outputs=[]
    for name,tree in [('parent',b),('off',r)]:
        dest=o/f'{name}-t2-{t2}.s'
        run(['cc','-Os','-S','-w','-Wno-implicit-function-declaration','-fno-ident',
          '-DFELUCCA_TARGET_T2='+str(t2),'-DFELUCCA_TARGET_T3=0','-DFELUCCA_SLICE=0','-DFELUCCA_ICONS=0',
          '-Ifirmware/hal','-Ifirmware/src','-Ibuild/gen','firmware/src/felucca.c','-o',str(dest)],f'codegen-{name}-{t2}',tree)
        asm=re.sub(r'^# [0-9]+ .*\n','',dest.read_text(),flags=re.M);outputs.append(asm)
    assert outputs[0]==outputs[1],t2
    res['full_off_codegen'][str(t2)]=hashlib.sha256(outputs[0].encode()).hexdigest()
# Actual T1/CPU2 test loop with read-only T3 capture at joined boundaries.
# MMIO-only CPU2 fields are stubs of the C0 last-joined diagnostic state, never
# the real C1 live stack/mailbox. T2 HAL tests cover that publication separately.
s=(r/'tests/grainstorm_t1_cpu2_test.c').read_text()
s='#define FELUCCA_TARGET_T2 1\n#define FELUCCA_TARGET_T3 1\n#include "'+str(r/'firmware/hal/fm1_t3.h')+'"\n'+s
needle='#include <assert.h>'
stubs='''
static uint32_t fm1_c1_marked=1,fm1_c1_on=1,fm1_c1_gave_up;
static struct{t2_stack_t user,super;uint32_t guard_invalid,job;} fm1_t2_c1_last;
#include "'''+str(r/'firmware/src/grainstorm_t3.c')+'''"
'''
s=s.replace(needle,needle+stubs)
s=s.replace('mix_block(out,CTL);h=hash', '''mix_block(out,CTL);
fm1_t3_foreground(block*1000u);fm1_t3_capture(block*1000u+1);fm1_t3_foreground(block*1000u+500);
assert(fm1_t3_view.packet.phase==t1.phase && fm1_t3_view.packet.owner==ow_state.state);
h=hash''')
(o/'cpu2.c').write_text(s)
owned=['-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1',
 '-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-DFELUCCA_GRAINSTORM_T1=1']
run(['cc','-O1','-g','-w',*inc,*owned,'-DFELUCCA_GRAIN_ONLY=0','-fsanitize=address,undefined',
 '-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all',str(o/'cpu2.c'),'-pthread','-lm','-o',str(o/'cpu2')],'cpu2-build')
res['active_cpu2']={}
for mode in range(4):
    for failure in [0,3]:
        for mask in ['auto','10']:
            name=f'cpu2-{mode}-{failure}-{mask}'
            args=[str(failure),mask,str(mode)]
            q=run([str(o/'cpu2'),*args],name)
            # frozen fresh T1 source/config output is authoritative reference.
            ref=previous['t1_fresh_results']['cpu2'][f'cpu-{mode}-{failure}-{mask}']
            assert q.stdout.strip()==ref.strip(),name
            res['active_cpu2'][name]=q.stdout.strip()
assert frozen=={str(f.relative_to(r)):sha(f) for f in src},'source changed during run'
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n')
print(json.dumps({k:v for k,v in res.items() if k!='t2'},indent=2))
