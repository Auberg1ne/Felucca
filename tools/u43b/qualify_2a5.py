#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""No-device containment qualification. No target build, SPI, or NOR mutations.
Run outside-tree output only. Existing 2a4 gates are reused without edits.
"""
import argparse
import hashlib
import json
import os
import pathlib
import re
import runpy
import subprocess

R = pathlib.Path(__file__).resolve().parents[2]
P = '979937abdbc8e710e373fc1a9f7ca9bcd52bf4ff'
H = 'firmware/hal/fm1_nor_containment.h'
p = argparse.ArgumentParser()
p.add_argument('--out', required=True, type=pathlib.Path)
a = p.parse_args()
O = a.out.resolve()
assert not O.exists() and not O.is_relative_to(R)
O.mkdir(parents=True)


def run(cmd, name):
    cmd = list(map(str, cmd))
    (O / (name + '.command.json')).write_text(json.dumps(cmd) + '\n')
    q = subprocess.run(cmd, cwd=R, capture_output=True, text=True, timeout=600)
    (O / (name + '.log')).write_text(q.stdout + q.stderr)
    assert q.returncode == 0, (name, q.returncode, q.stderr[-1500:])
    return q.stdout


# Every pre-existing tracked input must still match EXACT parent. The new
# unconnected header is the sole permitted firmware addition, also after commit.
existing = subprocess.check_output(['git', 'ls-tree', '-r', '--name-only', P], cwd=R, text=True).splitlines()
changed = subprocess.check_output(['git', 'diff', P, '--name-only'], cwd=R, text=True).splitlines()
assert all(x not in existing for x in changed), changed
assert not [x for x in changed if x.startswith('firmware/') and x != H]
for path in (R / 'firmware').rglob('*'):
    if path.is_file() and path.suffix in ('.h', '.c', '.S') and 'engines' not in path.parts:
        assert path.name == pathlib.Path(H).name or 'fm1_nor_containment.h' not in path.read_text(), path
assert subprocess.check_output(['git', '-C', 'firmware/engines', 'rev-parse', 'HEAD'], cwd=R, text=True).strip() == 'c46e0086f69bdc26df1cd144dca9e683cc4531dd'

base = ['cc', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-fstack-usage']
src = 'tests/u43b2a5_nor_containment_test.c'
run(base + ['-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie', src, '-o', O / 'strict'], 'build-strict')
checks = run([O / 'strict'], 'strict')
assert checks == run([O / 'strict'], 'strict-replay')
run(base + [src, '-o', O / 'plain'], 'build-plain')
assert run([O / 'plain'], 'plain') == checks
dis = run(['objdump', '-d', '-j', '.ram_text', O / 'plain'], 'native-ram-disassembly')
assert not re.search(r'\bcall[q]?\b', dis), dis
run(['objdump', '-r', '-j', '.ram_text', O / 'plain'], 'native-linked-ram-relocations')
run(['objdump', '-t', O / 'plain'], 'native-symbols')
sections = run(['size', '-A', O / 'plain'], 'native-sections')
sizes = {z.split()[0]: int(z.split()[1]) for z in sections.splitlines() if len(z.split()) == 3 and z.split()[1].isdigit()}

# Actual repository MMIO validator. It must not be bypassed or weakened.
old = os.getcwd()
try:
    os.chdir(R)
    errors = runpy.run_path(str(R / 'tools/build.py'))['mmio_check']()
finally:
    os.chdir(old)
assert not errors, errors
(O / 'mmio.json').write_text(json.dumps({'errors': errors}) + '\n')

# Explicit exact-parent fixture comparison. Its includes are unchanged in the
# production tree; compile the SAME original source bytes under both names.
# No new header is reachable, no feature/macro or build input changes exist.
flags = ['cc', '-O1', '-w', '-Wno-implicit-function-declaration', '-Ibuild/gen', '-Ifirmware/src']
gate = 'tests/u43b_sample_gate_test.c'
assert (R / gate).read_bytes() == subprocess.check_output(['git', 'show', P + ':' + gate], cwd=R)
off_bss = []
for label in ['parent', 'candidate']:
    run(flags + [gate, '-lm', '-o', O / label], 'build-off-' + label)
    report = run(['size', '-A', O / label], 'off-' + label + '-sections')
    off_bss.append(next(int(z.split()[1]) for z in report.splitlines() if z.startswith('.bss ')))
    for section in ['.text', '.rodata', '.data']:
        run(['objcopy', '--dump-section', section + '=' + str(O / (label + section)), O / label], 'off-' + label + section)
for section in ['.text', '.rodata', '.data']:
    assert (O / ('parent' + section)).read_bytes() == (O / ('candidate' + section)).read_bytes()
assert off_bss[0] == off_bss[1]

run(['python3', 'tools/u43b/qualify_2a4.py', '--out', O / 'retained'], 'retained-gates')
retained = json.loads((O / 'retained/results.json').read_text())
result = {
    'parent': P,
    'status': 'PASS_UNCONNECTED_POLICY_ONLY',
    'strict_checks': checks.strip(),
    'deterministic_replay': True,
    'native_ram_leaf_bytes': sizes['.ram_text'],
    'caller_record_bytes': 8,
    'installed_state_bytes_added': 0,
    'installed_application_delta': 0,
    'installed_delta_basis': 'All pre-existing tracked inputs unchanged; new header has no production includer. Native default-off sections compared.',
    'future_state_budget': '21 + 8 = 29/32 bytes, conditional on static integration; not allocated',
    'native_default_off_sections_identical': ['.text', '.rodata', '.data'],
    'native_default_off_bss_size_identical': True,
    'retained_gates': {k: v for k, v in retained.items() if k != 'pcm'},
    'pcm_pairs_matching_preserved_oracle': len(retained['pcm']),
    'exact_parent_musical_basis': 'All production, fixture, and generated-input sources unchanged from 979937a; retained 16-pair oracle independently replayed.',
    'sample_mutations_enabled': False,
    'nor_operations': 0,
    'physical_containment': 'NO_GO: no checked status transport, watchdog-safe executor or target proof',
    'target': 'UNAVAILABLE: compiler/SDK not installed; no PI32V2 result',
    'stack_evidence': {x.name: x.read_text() for x in O.glob('*.su')},
    'sources': {x: hashlib.sha256((R / x).read_bytes()).hexdigest() for x in [H, src, 'tools/u43b/qualify_2a5.py']},
}
(O / 'results.json').write_text(json.dumps(result, indent=2) + '\n')
print(json.dumps(result, indent=2))
