#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fresh T1 host qualification. Never builds target firmware or publishes Git."""
import argparse
import hashlib
import json
import pathlib
import subprocess

p = argparse.ArgumentParser()
p.add_argument('--baseline-tree', type=pathlib.Path, required=True)
p.add_argument('--out', type=pathlib.Path, required=True)
a = p.parse_args()
r = pathlib.Path(__file__).resolve().parents[1]
b = a.baseline_tree.resolve()
o = a.out.resolve()
assert not o.exists() and not o.is_relative_to(r)
assert subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=b, text=True).strip() == '057293944e33a33e0074828158b224fab020e8be'
assert not subprocess.check_output(['git', 'status', '--porcelain'], cwd=b)
assert subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=r/'firmware/engines', text=True).strip() == 'c46e0086f69bdc26df1cd144dca9e683cc4531dd'
o.mkdir(parents=True)
common = ['cc', '-O1', '-g', '-w', '-Wno-implicit-function-declaration',
          '-ffp-contract=off', '-Ibuild/gen', '-Ifirmware/src', '-Itests',
          '-fsanitize=address,undefined', '-fno-sanitize-recover=all']
owned = ['-DFELUCCA_VOICE_LIFECYCLE=1', '-DFELUCCA_OWNERSHIP_SHADOW=1',
         '-DFELUCCA_STAGED_INPUT=1', '-DFELUCCA_OWNED_INPUT_TEST=1',
         '-DFELUCCA_OWNED_RELEASE_TEST=1', '-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
legacy = ['-fno-sanitize=signed-integer-overflow,shift']
gate = ['-DFELUCCA_GRAINSTORM_T1=1']
results = {'baseline': '057293944e33a33e0074828158b224fab020e8be',
           'compiler': subprocess.check_output(['cc', '--version'], text=True).splitlines()[0],
           'headers': {f.name: hashlib.sha256(f.read_bytes()).hexdigest()
                       for f in sorted((r/'build/gen').glob('*.h'))}}
inputs = ['firmware/src/grainstorm_t1.h', 'firmware/src/fx.c',
          'firmware/src/ownership_shadow.h', 'firmware/src/seq.c',
          'tests/grainstorm_t1_test.c', 'tests/grainstorm_t1_cpu2_test.c',
          'tests/ownership_lifecycle_test.c', 'tests/run_grainstorm_t1.py']
results['inputs'] = {name: hashlib.sha256((r/name).read_bytes()).hexdigest() for name in inputs}

def build(name, source, flags, native=False):
    exe = o/name
    cmd = (['cc', '-O2', '-g', '-w', '-Wno-implicit-function-declaration',
            '-ffp-contract=off', '-fstack-usage', '-Ibuild/gen', '-Ifirmware/src', '-Itests']
           if native else common) + flags + [str(source), '-lm', '-o', str(exe)]
    (o/(name+'-command.json')).write_text(json.dumps(cmd))
    with (o/(name+'-build.log')).open('w') as log:
        subprocess.run(cmd, cwd=r, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=240)
    return exe

def repeat(exe, args=(), label=None):
    runs = [subprocess.run([str(exe), *map(str, args)], cwd=r,
                          capture_output=True, check=True, timeout=180) for _ in range(2)]
    assert (runs[0].stdout, runs[0].stderr) == (runs[1].stdout, runs[1].stderr), (exe, args)
    text = (runs[0].stdout+runs[0].stderr).decode()
    (o/((label or exe.name)+'.log')).write_text(text)
    return text

strict = build('strict', r/'tests/grainstorm_t1_test.c', owned+gate)
results['strict'] = repeat(strict, ['pure'])
caller = build('caller', r/'tests/grainstorm_t1_test.c', owned+gate+legacy)
results['caller'] = repeat(caller)

# The old lifecycle remains independently testable with the new caller off.
old = build('lifecycle', r/'tests/ownership_lifecycle_test.c', owned+legacy)
results['lifecycle'] = repeat(old)
for name, kind in [('rejected', 0), ('wet_tail', 1)]:
    x = repeat(old, [kind, 0], name+'-omit')
    y = repeat(old, [kind, 1], name+'-request')
    assert x == y, name
    results[name] = x

cpu = build('cpu2', r/'tests/grainstorm_t1_cpu2_test.c',
            owned+gate+legacy+['-DFELUCCA_GRAIN_ONLY=0', '-pthread'])
results['cpu2'] = {}
for mode in range(4):
    for failure in range(4):
        for mask in ['1', '3', '5', '10', '12', 'rot', 'auto']:
            name = f'cpu-{mode}-{failure}-{mask}'
            results['cpu2'][name] = repeat(cpu, [failure, mask, mode], name).strip()

results['legacy'] = {}
for profile, flags in [('off', []), ('infrastructure', owned)]:
    pair = []
    for name, tree in [('base', b), ('t1', r)]:
        exe = build('legacy-'+profile+'-'+name, r/'tests/ownership_lifecycle_legacy_test.c',
                    flags+legacy+[f'-DSHADOW_UI_SOURCE="{tree}/tests/ui_test.c"'])
        pair.append(repeat(exe))
    assert pair[0] == pair[1], profile
    results['legacy'][profile] = pair[1]

# Same native harness, generated inputs, and compiler in all profiles. T1-on is
# a code/storage footprint probe, not a latency or active-session benchmark.
results['resources'] = {}
for profile, flags in [('off', []), ('infrastructure', owned), ('t1', owned+gate)]:
    for name, tree in [('base', b), ('t1', r)] if profile != 't1' else [('t1', r)]:
        key = profile+'-'+name
        exe = build('size-'+key, r/'tests/grain_sparkle_bench.c',
                    flags+[f'-DSPARKLE_UI_SOURCE="{tree}/tests/ui_test.c"'], native=True)
        sections = {}
        for line in subprocess.check_output(['size', '-A', str(exe)], text=True).splitlines():
            parts = line.split()
            if len(parts)>1 and parts[0] in ['.text', '.rodata', '.data', '.bss']:
                sections[parts[0]] = int(parts[1])
        blobs = {}
        for section in ['.text', '.rodata', '.data']:
            dest = o/(key+section+'.bin')
            subprocess.run(['objcopy', '-O', 'binary', '--only-section='+section, str(exe), str(dest)], check=True)
            blobs[section] = hashlib.sha256(dest.read_bytes()).hexdigest()
        results['resources'][key] = {'sections': sections, 'sha256': blobs}
    if profile != 't1':
        assert results['resources'][profile+'-base'] == results['resources'][profile+'-t1'], profile

assert results['inputs'] == {name: hashlib.sha256((r/name).read_bytes()).hexdigest() for name in inputs}, 'source changed during qualification'
(o/'results.json').write_text(json.dumps(results, indent=2)+'\n')
print(json.dumps(results, indent=2))
