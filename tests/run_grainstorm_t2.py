#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""T2 native qualification. Outputs outside source. Does not build/flash target."""
import argparse, hashlib, importlib.util, json, os, pathlib, re, subprocess
p=argparse.ArgumentParser()
p.add_argument('--parent-tree',type=pathlib.Path,required=True)
p.add_argument('--t1-results',type=pathlib.Path,required=True)
p.add_argument('--out',type=pathlib.Path,required=True)
a=p.parse_args(); r=pathlib.Path(__file__).resolve().parents[1]
b=a.parent_tree.resolve(); o=a.out.resolve()
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='2eec7afb93b3dadfd29655de381fd71aede99b78'
assert not subprocess.check_output(['git','status','--porcelain'],cwd=b)
assert not o.exists() and not o.is_relative_to(r)
o.mkdir(parents=True)
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def run(cmd,name,cwd=r):
    with (o/(name+'.log')).open('w') as f:
        subprocess.run(cmd,cwd=cwd,stdout=f,stderr=subprocess.STDOUT,check=True,timeout=600)
    return (o/(name+'.log')).read_text()
def overlay(tree,dest):
    s=(tree/'firmware/hal/fm1_cpu1.h').read_text()
    s=s.replace('#include "fm1_sys.h"', '// #include "fm1_sys.h"')
    s=s.replace('#define FM1_C1_CLK (*(volatile uint32_t *)0x00010008u)','#define FM1_C1_CLK regs[0]\n#define FM1_C1_CON regs[1]\n#define fm1_cpu1_halt halt_mock')
    s=s.replace('#define FM1_C1_T4 (*(volatile uint32_t *)0x10804u)', '#define FM1_C1_T4 ticks_mock()')
    s=s.replace('#define FM1_C1_SYNC() __asm__ volatile("csync" ::: "memory")','#define FM1_C1_SYNC() sync_mock()')
    s=s.replace('extern uint32_t _c1_ustack[], _c1_sstack_top[];', 'static uint32_t _c1_ustack[1088];\n#define _c1_sstack_top (_c1_ustack+1088)')
    for i,address in enumerate(['0x1EEF2D8u','0x1EEF2DCu','0x1EEF2E0u','0x1EEF2E4u','0x1EEF2D0u','0x01C7FFF8u'],2):
     s=s.replace('*(volatile uint32_t *)'+address, 'regs['+str(i)+']')
    s=s.replace('*(volatile uint32_t *)(0x1EEF300u + 4u * i)', 'regs[16+i]')
    s=s.replace('volatile uint32_t job, arg;', '_Atomic uint32_t job, arg;')
    s=s.replace('void (*volatile fn)(uint32_t);', '_Atomic(void (*)(uint32_t)) fn;')
    s=s.replace('volatile uint32_t check;', '_Atomic uint32_t check;')
    s=s.replace('volatile uint32_t alive, done;', '_Atomic uint32_t alive, done;')
    s=s.replace('volatile uint32_t bad, bad_job, bad_done, bad_fn;', '_Atomic uint32_t bad, bad_job, bad_done, bad_fn;')
    s=s.replace('volatile uint32_t fm1_c1_trace;', '_Atomic uint32_t fm1_c1_trace;')
    (dest/'fm1_cpu1_host.h').write_text(s)
    (dest/'fm1_t2.h').write_bytes((r/'firmware/hal/fm1_t2.h').read_bytes())

t1=json.loads((a.t1_results/'results.json').read_text())
assert t1['inputs']=={n:sha(r/n) for n in t1['inputs']}
assert t1['headers']=={f.name:sha(f) for f in sorted((r/'build/gen').glob('*.h'))}
assert len(t1['cpu2'])==112
# Run the actual builder's architectural validator, without requiring a target
# compiler. Keep its implementation and rules unchanged.
spec=importlib.util.spec_from_file_location('t2_build_validation',r/'tools/build.py')
builder=importlib.util.module_from_spec(spec);spec.loader.exec_module(builder)
errors=builder.mmio_check()
assert not errors, '\n'.join(errors)
results={'register_access':'PASS: actual tools/build.py mmio_check; no exceptions',
 'parent':'2eec7afb93b3dadfd29655de381fd71aede99b78',
 'compiler':subprocess.check_output(['cc','--version'],text=True).splitlines()[0],
 't1_fresh_results':t1,'t1_results_sha256':sha(a.t1_results/'results.json')}
source_names=['firmware/hal/fm1_t2.h','firmware/hal/fm1_cpu1.h','firmware/src/audio.c','firmware/src/main.c','firmware/crt0.S','tools/build.py','tests/grainstorm_t2_measure_test.c','tests/grainstorm_t2_hal_test.c','tests/grainstorm_t2_audio_test.c','tests/grainstorm_t2_resource_test.c','tests/run_grainstorm_t2.py']
source_before={n:sha(r/n) for n in source_names}
common=['cc','-O1','-g','-Wall','-Wextra','-Werror','-Wno-unused-function',
 '-fsanitize=address,undefined','-fno-sanitize-recover=all']
run(common+[str(r/'tests/grainstorm_t2_measure_test.c'),'-o',str(o/'measure')],'measure-build')
results['strict']=run([str(o/'measure')],'measure')
for name,tree in [('parent',b),('t2',r)]:
    d=o/name; d.mkdir();overlay(tree,d)
# Actual HAL thread test uses target C control flow with only MMIO, clock, halt,
# csync and shared mailbox atomics adapted for C11 host threads.
run(common+['-DFELUCCA_TARGET_T2=1','-I'+str(o/'t2'),'-pthread',
 str(r/'tests/grainstorm_t2_hal_test.c'),'-o',str(o/'hal')],'hal-build')
results['hal']=[run([str(o/'hal')],'hal-'+str(i)).strip() for i in range(10)]
assert len(set(results['hal']))==1
# Actual IRQ C body: synthetic nesting, wrap, overload and preserved exclusive metrics.
outputs=[]
for name,tree,flag in [('parent',b,0),('off',r,0),('on',r,1)]:
    exe=o/('audio-'+name)
    run(common+['-DFELUCCA_TARGET_T2='+str(flag),
      '-DT2_AUDIO_SOURCE="'+str(tree/'firmware/src/audio.c')+'"',
      str(r/'tests/grainstorm_t2_audio_test.c'),'-o',str(exe)],'audio-build-'+name)
    outputs.append(run([str(exe)],'audio-'+name))
assert len(set(outputs))==1
results['actual_irq']=outputs[0].strip()
# Fresh 96 exact PCM + logical/decoder/RNG signature pairs at C0/25/50/100.
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off',
 '-Ibuild/gen','-Ifirmware/src','-fsanitize=address,undefined',
 '-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all',
 '-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1']
for name,tree in [('parent',b),('t2',r)]:
    run(f+['-DGRANULAR_QUALITY_UI_SOURCE="'+str(tree/'tests/ui_test.c')+'"',
      'tests/granular_quality_test.c','-lm','-o',str(o/('pcm-'+name))],'pcm-build-'+name)
results['pcm_pairs']={}
for amount in [0,25,50,100]:
    for kind in range(4):
        for case in range(6):
            pair=[]
            for name in ['parent','t2']:
                path=o/(name+'.pcm')
                env={**os.environ,'GRC_VALUE':str(amount)}
                q=subprocess.run([str(o/('pcm-'+name)),str(kind),str(case),str(path)],
                    cwd=r,env=env,capture_output=True,check=True,timeout=60)
                pair.append((q.stdout,q.stderr,sha(path)))
            assert pair[0]==pair[1],(amount,kind,case)
            results['pcm_pairs'][f'{amount}/{kind}/{case}']={'record':json.loads(pair[0][0]),'pcm_sha256':pair[0][2]}
assert len(results['pcm_pairs'])==96

# Default-off startup preprocessing exact; IRQ wrappers unchanged.
for name,tree in [('parent',b),('t2',r)]:
    run(['cc','-E','-P','firmware/crt0.S','-o',str(o/(name+'-crt.s'))],name+'-crt',tree)
assert (o/'parent-crt.s').read_bytes()==(o/'t2-crt.s').read_bytes()
assert (r/'firmware/hal/fm1_isr.S').read_bytes()==(b/'firmware/hal/fm1_isr.S').read_bytes()
# Actual complete C TU, native compiler assembly without executing target asm.
# Strip only compiler inline-asm source-line COMMENT markers, not instructions.
for name,tree in [('parent',b),('t2',r)]:
    run(['cc','-Os','-S','-w','-Wno-implicit-function-declaration','-fno-ident',
     '-DFELUCCA_SLICE=0','-DFELUCCA_ICONS=0','-Ifirmware/hal','-Ifirmware/src','-Ibuild/gen',
     'firmware/src/felucca.c','-o',str(o/(name+'-off.s'))],name+'-asm',tree)
    asm=(o/(name+'-off.s')).read_text()
    asm=re.sub(r'^# [0-9]+ .*\n','',asm,flags=re.M)
    (o/(name+'-off-normalized.s')).write_text(asm)
assert (o/'parent-off-normalized.s').read_bytes()==(o/'t2-off-normalized.s').read_bytes()
results['default_off_assembly_sha256']=sha(o/'t2-off-normalized.s')
results['native_resources']={}
for name,tree,flag in [('parent',b,0),('off',r,0),('on',r,1)]:
    inc=o/('parent' if name=='parent' else 't2');exe=o/('resource-'+name)
    run(['cc','-Os','-g','-Wall','-Wextra','-Werror','-Wno-unused-function','-fstack-usage',
       '-DFELUCCA_TARGET_T2='+str(flag),'-I'+str(inc),
       str(r/'tests/grainstorm_t2_resource_test.c'),'-o',str(exe)],'resource-build-'+name)
    results['native_resources'][name]={'sections':{},'blobs':{}}
    for line in subprocess.check_output(['size','-A',str(exe)],text=True).splitlines():
        x=line.split()
        if len(x)>1 and x[0] in ['.text','.c1_text','.rodata','.data','.bss']:
            results['native_resources'][name]['sections'][x[0]]=int(x[1])
    for section in ['.text','.c1_text','.rodata','.data']:
        f=o/(name+section+'.bin')
        subprocess.run(['objcopy','-O','binary','--only-section='+section,str(exe),str(f)],check=True)
        results['native_resources'][name]['blobs'][section]=sha(f)
    results['native_resources'][name]['output']=run([str(exe)],'resource-run-'+name).strip()
assert results['native_resources']['parent']==results['native_resources']['off']
# Verify source boundaries and startup mark ordering, actual linker/assembly sizes.
crt=(r/'firmware/crt0.S').read_text()
assert crt.index('cli')<crt.index('sp = _ustack_top')<crt.index('call fm1_t2_boot_hold')<crt.index('r1 = _ustack_lo')<crt.index('call fm1_cstart')
ld=(r/'firmware/app.ld').read_text()
for n,v in [('ustack_lo','01C74100'),('ustack_top','01C7A000'),('sstack_lo','01C7A100'),('sstack_top','01C7C000')]: assert '_'+n+' = 0x'+v in ld
c1asm=(r/'firmware/hal/fm1_cpu1.S').read_text()
assert '.space 4096' in c1asm and '.space 256' in c1asm
# C1 loop must contain no struct aggregate copies or new direct helper calls.
body=(r/'firmware/hal/fm1_cpu1.h').read_text().split('void __attribute__')[1].split('/* hold core 1:')[0]
assert 'fm1_t2_c1.user=' not in body and 't2_stack_t u=' not in body
results['inputs']={str(f.relative_to(r)):sha(f) for f in [r/'firmware/hal/fm1_t2.h',r/'firmware/hal/fm1_cpu1.h',r/'firmware/src/audio.c',r/'firmware/src/main.c',r/'firmware/crt0.S',r/'tools/build.py',r/'tests/grainstorm_t2_measure_test.c',r/'tests/grainstorm_t2_hal_test.c',r/'tests/grainstorm_t2_resource_test.c',r/'tests/grainstorm_t2_audio_test.c',pathlib.Path(__file__).resolve()]}
assert source_before=={n:sha(r/n) for n in source_names}, 'source changed during run'
(o/'results.json').write_text(json.dumps(results,indent=2)+'\n')
print(json.dumps({k:v for k,v in results.items() if k!='t1_fresh_results'},indent=2))
