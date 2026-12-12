#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Unconnected checked SPI and preparation tests; no target or device access."""
import argparse
import hashlib
import json
import pathlib
import re
import runpy
import subprocess
import time

R = pathlib.Path(__file__).resolve().parents[2]
P = 'a0e7a3df89d1fe4ace20057bae38f5b2efe53caa'
H = 'firmware/hal/fm1_nor_checked_spi.h'
parser = argparse.ArgumentParser()
parser.add_argument('--out', required=True, type=pathlib.Path)
O = parser.parse_args().out.resolve()
assert not O.exists() and not O.is_relative_to(R)
O.mkdir(parents=True)


def run(cmd, name):
    cmd = list(map(str, cmd))
    (O / (name + '.command.json')).write_text(json.dumps(cmd) + '\n')
    start = time.perf_counter()
    q = subprocess.run(cmd, cwd=R, capture_output=True, text=True, timeout=600)
    (O / (name + '.log')).write_text(q.stdout + q.stderr)
    assert q.returncode == 0, (name, q.stderr[-1800:])
    return q.stdout.strip(), time.perf_counter() - start


prior = set(subprocess.check_output(['git', 'ls-tree', '-r', '--name-only', P], cwd=R, text=True).splitlines())
changed = subprocess.check_output(['git', 'diff', P, '--name-only'], cwd=R, text=True).splitlines()
assert all(x not in prior for x in changed), changed
assert not [x for x in changed if x.startswith('firmware/') and x != H]
for path in (R / 'firmware').rglob('*'):
    if path.is_file() and path.suffix in ('.h', '.c', '.S') and 'engines' not in path.parts:
        assert path.name == pathlib.Path(H).name or 'fm1_nor_checked_spi.h' not in path.read_text(), path
assert subprocess.check_output(['git', '-C', 'firmware/engines', 'rev-parse', 'HEAD'], cwd=R, text=True).strip() == 'c46e0086f69bdc26df1cd144dca9e683cc4531dd'

flags = ['cc', '-O1', '-g', '-fno-builtin', '-Werror=implicit-function-declaration',
         '-Wno-int-to-pointer-cast', '-Wno-pointer-to-int-cast', '-fstack-usage',
         '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie', '-Ibuild/gen', '-Ifirmware/src']
result = {}
for name, src in [('spi', 'tests/u43b2a6_checked_spi_test.c'),
                  ('containment', 'tests/u43b2a5_nor_containment_test.c'),
                  ('capacity', 'tests/u43b2a6_capacity_test.c')]:
    run(flags + [src, '-lm', '-o', O / name], 'build-' + name)
    text, elapsed = run([O / name], name)
    assert run([O / name], name + '-replay')[0] == text
    result[name] = {'output': text, 'native_fixture_wall_seconds': elapsed}
plain = ['cc', '-Os', '-Wall', '-Wextra', '-Werror', '-fstack-usage', 'tests/u43b2a6_checked_spi_test.c', '-o', O / 'spi-plain']
run(plain, 'build-spi-plain')
assert run([O / 'spi-plain'], 'spi-plain')[0] == result['spi']['output']
dis = run(['objdump', '-d', '-j', '.ram_text', O / 'spi-plain'], 'native-ram-disassembly')[0]
assert not re.search(r'\bcall[q]?\b', dis), dis
run(['objdump', '-r', '-j', '.ram_text', O / 'spi-plain'], 'native-ram-relocations')
sizes = run(['size', '-A', O / 'spi-plain'], 'native-sections')[0]
section = {x.split()[0]: int(x.split()[1]) for x in sizes.splitlines() if len(x.split()) == 3 and x.split()[1].isdigit()}

for name, cmd in [('sample-contract', ['node', 'tools/u43b/test_sample_contract_2a6.mjs']),
                  ('transfer-legacy-fixture', ['node', 'tools/u43/test_transfer.mjs']),
                  ('browser-policy', ['node', 'web/test_physical_connection.mjs']),
                  ('browser-samples', ['node', 'web/test_sample_laboratory.mjs'])]:
    text, elapsed = run(cmd, name)
    result[name] = {'output': text, 'native_fixture_wall_seconds': elapsed}

# Default-off native fixture versus the verified exact-parent bytes. The parent
# file and every existing production input are unchanged; no alternate macro.
gate = 'tests/u43b_sample_gate_test.c'
assert (R / gate).read_bytes() == subprocess.check_output(['git', 'show', P + ':' + gate], cwd=R)
bss = []
for label in ['parent', 'candidate']:
    run(['cc', '-O1', '-Werror=implicit-function-declaration', '-Ibuild/gen', '-Ifirmware/src', gate, '-lm', '-o', O / label], 'build-off-' + label)
    report = run(['size', '-A', O / label], 'off-' + label + '-sections')[0]
    bss.append(next(int(x.split()[1]) for x in report.splitlines() if x.startswith('.bss ')))
    for sec in ['.text', '.rodata', '.data']:
        run(['objcopy', '--dump-section', sec + '=' + str(O / (label + sec)), O / label], 'off-' + label + sec)
for sec in ['.text', '.rodata', '.data']:
    assert (O / ('parent' + sec)).read_bytes() == (O / ('candidate' + sec)).read_bytes()
assert bss[0] == bss[1]
assert not runpy.run_path(str(R / 'tools/build.py'))['mmio_check']()
run(['python3', 'tools/u43b/qualify_2a4.py', '--out', O / 'retained'], 'retained')
retained = json.loads((O / 'retained/results.json').read_text())
result.update(parent=P, status='PASS_UNCONNECTED_TRANSPORT_AND_PREPARATION_ONLY',
              native_spi_leaf_bytes=section['.ram_text'],
              native_stack_frames={p.name: p.read_text() for p in O.glob('*.su')},
              installed_runtime_delta={'code': 0, 'state': 0, 'pool': 0},
              installed_delta_basis='New header has no production includer; pre-existing tracked inputs unchanged',
              explicit_maintenance_bytes=21, future_containment_record_bytes=8,
              future_containment_total=29, maintenance_limit=32,
              native_default_off_sections_identical=['.text', '.rodata', '.data'],
              native_default_off_bss_size_identical=True,
              retained=retained, pcm_pairs=len(retained['pcm']),
              sample_mutations_enabled=False, physical_nor_operations=0,
              target='External .5a results reported; .6 not built or binary-reviewed',
              watchdog_executor='NOT IMPLEMENTED: hardware-supported terminal disposition unresolved',
              source_sha256={p: hashlib.sha256((R / p).read_bytes()).hexdigest() for p in [H, 'tests/u43b2a6_checked_spi_test.c', 'tests/u43b2a6_capacity_test.c', 'tools/u43b/qualify_2a6.py', 'tools/u43b/test_sample_contract_2a6.mjs']})
(O / 'results.json').write_text(json.dumps(result, indent=2) + '\n')
print(json.dumps({k: v for k, v in result.items() if k != 'retained'}, indent=2))
