#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F1 actual-header diagnostic gates plus baseline acoustic/ownership equality."""
import argparse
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
assert subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=b, text=True).strip() == '288b87edb42bbe76c9af4da0219318c21a118d01'
assert not subprocess.check_output(['git', 'status', '--porcelain'], cwd=b)
o.mkdir(parents=True)
common = ['cc', '-O1', '-g', '-w', '-Wno-implicit-function-declaration',
          '-ffp-contract=off', '-Ibuild/gen', '-Ifirmware/src', '-Itests',
          '-fsanitize=address,undefined', '-fno-sanitize-recover=all']
owned = ['-DFELUCCA_VOICE_LIFECYCLE=1', '-DFELUCCA_OWNERSHIP_SHADOW=1',
         '-DFELUCCA_STAGED_INPUT=1', '-DFELUCCA_OWNED_INPUT_TEST=1',
         '-DFELUCCA_OWNED_RELEASE_TEST=1']

def qualify(name, source, flags):
    exe = o / name
    cmd = common + flags + [str(source), '-lm', '-o', str(exe)]
    (o / (name + '-command.json')).write_text(json.dumps(cmd))
    with (o / (name + '-build.log')).open('w') as log:
        subprocess.run(cmd, cwd=r, stdout=log, stderr=subprocess.STDOUT, check=True)
    runs = [subprocess.run([str(exe)], cwd=r, capture_output=True, check=True)
            for _ in range(2)]
    result = (runs[0].stdout, runs[0].stderr)
    assert result == (runs[1].stdout, runs[1].stderr), name
    (o / (name + '.log')).write_bytes(result[0] + result[1])
    return result

results = {}
for voice, input_ in [(0, 0), (1, 0), (0, 1), (1, 1)]:
    name = f'strict-{voice}-{input_}'
    flags = [f'-DFELUCCA_VOICE_OBSERVER={voice}',
             f'-DFELUCCA_INPUT_OBSERVER={input_}']
    result = qualify(name, r / 'tests/ownership_work_counter_test.c', flags)
    results[name] = result[0].decode()

# These real-render suites retain only their historical DSP arithmetic exclusions.
legacy = ['-fno-sanitize=signed-integer-overflow,shift']
for name in ['ownership_shadow_test', 'owned_input_transaction_test', 'owned_release_test']:
    values = []
    for label, tree in [('base', b), ('f1', r)]:
        flags = owned + legacy + [f'-DSHADOW_UI_SOURCE="{tree}/tests/ui_test.c"']
        values.append(qualify(name + '-' + label, r / 'tests' / (name + '.c'), flags))
    assert values[0] == values[1], name
    results[name] = values[1][0].decode()
(o / 'results.json').write_text(json.dumps(results, indent=2) + '\n')
print(json.dumps(results, indent=2))
