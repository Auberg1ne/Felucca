#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Independent loader/include-context regression; no target or device I/O.
The exact parent worktree is read only. All output is outside both worktrees.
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
P = 'b97f506af9dfc0fc591dc65a53834a13a7b7748f'
p = argparse.ArgumentParser()
p.add_argument('--out', required=True, type=pathlib.Path)
p.add_argument('--parent-tree', required=True, type=pathlib.Path)
a = p.parse_args()
O, B = a.out.resolve(), a.parent_tree.resolve()
assert not O.exists() and not O.is_relative_to(R) and not O.is_relative_to(B)
O.mkdir(parents=True)
assert subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=B, text=True).strip() == P


def run(cmd, name, cwd=R, fail=False):
    cmd = list(map(str, cmd))
    (O / (name + '.command.json')).write_text(json.dumps(cmd) + '\n')
    q = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=600)
    (O / (name + '.log')).write_text(q.stdout + q.stderr)
    assert (q.returncode != 0) if fail else (q.returncode == 0), (name, q.stderr[-1800:])
    return q


# Only the standalone loader may change in production. No global fallback.
changed = subprocess.check_output(['git', 'diff', P, '--name-only', '--', 'firmware', 'assets', 'web'], cwd=R, text=True).splitlines()
assert changed == ['firmware/loader/loader.c'], changed
loader = (R / 'firmware/loader/loader.c').read_text()
assert loader.count('#define SM_MIDI_REJECT(st, a, b) 0') == 1
assert loader.index('#define SM_MIDI_REJECT') < loader.index('#include "../src/usb.c"') < loader.index('#undef SM_MIDI_REJECT')
for path in ['firmware/src/usb.c', 'firmware/src/core.h', 'firmware/src/sample_producer_fence.h', 'firmware/src/storage_hw.c', 'firmware/hal/fm1_flash.h']:
    assert (R / path).read_bytes() == (B / path).read_bytes(), path

syntax = ['cc', '-std=gnu11', '-fno-builtin', '-fsyntax-only', '-Werror=implicit-function-declaration',
          '-Wno-int-to-pointer-cast', '-Wno-pointer-to-int-cast', '-Ifirmware/hal', '-Ifirmware/src', '-Ibuild/gen']
negative = run(syntax + ['firmware/loader/loader.c'], 'loader-parent-negative', B, True)
assert re.findall(r'error: implicit declaration of function [‘\']([^’\']+)', negative.stderr) == ['SM_MIDI_REJECT']
run(syntax + ['firmware/loader/loader.c'], 'loader-fixed-syntax')
# Whole independent loader preprocessing matches parent with ONLY the explicitly
# intended loader hook supplied. No target assembly/link qualification claimed.
cpp = [x for x in syntax if x != '-fsyntax-only'] + ['-E', '-P']
actual = run(cpp + ['firmware/loader/loader.c'], 'loader-fixed-preprocessed').stdout
expected = run(cpp + ['-DSM_MIDI_REJECT(st,a,b)=0', 'firmware/loader/loader.c'], 'loader-parent-context-preprocessed', B).stdout
assert actual == expected, 'Loader semantics differ beyond missing include context'
assert not re.search(r'\b(?:SM_|FSR_)[A-Z0-9_]+\s*\(', actual)

features = ['ALPHA', 'HOLD', 'RELEASE', 'COUNTERPOINT', 'CONDUCTOR', 'MOTION', 'CHAOS', 'SPACE', 'CONDUCTING', 'MEMORY', 'MORPH', 'SEQUENCE']
owned = ['-DFELUCCA_' + x + '=1' for x in ['GRAINSTORM_ALPHA', 'VOICE_LIFECYCLE', 'OWNERSHIP_SHADOW', 'STAGED_INPUT', 'OWNED_INPUT_TEST', 'OWNED_RELEASE_TEST', 'OWNERSHIP_LIFECYCLE_TEST']]
full = ['-DFELUCCA_GRAINSTORM_' + x + '=1' for x in features[1:]]
# Native syntax audit of production application; inherited graph warnings are
# ERRORS, preserved and compared to parent, not suppressed or relabelled PASS.
app = syntax + owned + full + ['-DFELUCCA_TARGET_T2=1', '-DFELUCCA_TARGET_T3=1', '-DFELUCCA_NATIVE_LAB=1', '-DFELUCCA_CPU2=1', '-DFELUCCA_OTA=1', '-DFELUCCA_SLICE=0', '-DFELUCCA_CDC=0', '-DFELUCCA_UAC=0', 'firmware/src/felucca.c']
failures = []
for label, tree in [('parent', B), ('candidate', R)]:
    q = run(app, 'app-strict-audit-' + label, tree, True)
    names = re.findall(r'error: implicit declaration of function [‘\']([^’\']+)', q.stderr)
    assert sorted(names) == ['graph_fm6', 'graph_wheel'], q.stderr
    assert len(re.findall(r'\berror:', q.stderr)) == 2, q.stderr
    failures.append(names)

strict = ['cc', '-O1', '-g', '-fno-builtin', '-Werror=implicit-function-declaration', '-Wno-int-to-pointer-cast', '-Wno-pointer-to-int-cast', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie', '-Ibuild/gen', '-Ifirmware/src']
results = {}
fixtures = [('midi', 'tests/midi_uart_test.c', []), ('uart', 'tests/uart_dma_test.c', []),
            ('usb-compact', 'tests/usb_desc_test.c', ['-DT_CDC=0', '-DT_UAC=0', '-DT_LAYOUT=0', '-DT_ON=0']),
            ('usb-composite', 'tests/usb_desc_test.c', ['-DT_CDC=1', '-DT_UAC=1', '-DT_LAYOUT=0', '-DT_ON=1']),
            ('storage-fault', 'tests/storage_fault_gate_test.c', []),
            ('producer', 'tests/u43b2a3_producer_test.c', owned + full),
            ('containment', 'tests/u43b2a5_nor_containment_test.c', [])]
for name, src, flags in fixtures:
    run(strict + flags + [src, '-lm', '-o', O / name], 'build-' + name)
    x = run([O / name], name).stdout
    assert x == run([O / name], name + '-replay').stdout
    results[name] = x.strip()
for cdc in [0, 1]:
    run(syntax + ['-DT_CDC=' + str(cdc), '-DHALF_FRAMES=128', 'tests/uac_test.c'], 'uac-independent-syntax-' + str(cdc))
run(syntax + owned + full + ['tests/hostsim.c'], 'hostsim-independent-syntax')

# Source include graph for every application, loader, simulator and native test
# root that reaches a maintenance-using shared C source. Conditional branches
# are conservatively included; this is not all build profiles compiled.
includes = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)
cache = {}


def closure(path):
    path = path.resolve()
    if path in cache:
        return cache[path]
    found = {path}
    cache[path] = found
    try:
        text = path.read_text()
    except (OSError, UnicodeError):
        return found
    for name in includes.findall(text):
        options = [path.parent / name, R / 'firmware/src' / name, R / 'firmware/hal' / name, R / 'build/gen' / name]
        q = next((x for x in options if x.is_file()), None)
        if q:
            found |= closure(q)
    return found


uses = re.compile(r'\b(?:SM_|FSR_)[A-Z0-9_]+\s*\(')
shared = {x for x in (R / 'firmware/src').glob('*.c') if uses.search(x.read_text())}
roots = [R / 'firmware/src/felucca.c', R / 'firmware/loader/loader.c', R / 'web/emu/felucca_web.c', *sorted((R / 'tests').glob('*.c'))]
audit = {}
for root in roots:
    dep = closure(root)
    relevant = dep & shared
    if not relevant:
        continue
    providers = [x for x in dep if x.name in ('core.h', 'sample_producer_fence.h', 'sample_storage_rendezvous.h') or x == R / 'firmware/loader/loader.c']
    assert providers, root
    audit[str(root.relative_to(R))] = {'shared_sources': sorted(str(x.relative_to(R)) for x in relevant), 'context_providers': sorted(str(x.relative_to(R)) for x in providers)}
(O / 'include-audit.json').write_text(json.dumps(audit, indent=2) + '\n')

# Actual native default-off section comparison: all application sources/input
# fixtures are parent-identical. Loader is not included in this translation unit.
sections = {}
for label, tree in [('parent', B), ('candidate', R)]:
    exe = O / ('off-' + label)
    run(['cc', '-O1', '-Werror=implicit-function-declaration', '-ffile-prefix-map=' + str(B) + '=' + str(R), '-Ibuild/gen', '-Ifirmware/src', tree / 'tests/u43b_sample_gate_test.c', '-lm', '-o', exe], 'build-off-' + label)
    text = run(['size', '-A', exe], 'sections-' + label).stdout
    sections[label] = {z.split()[0]: int(z.split()[1]) for z in text.splitlines() if len(z.split()) == 3 and z.split()[1].isdigit()}
    for sec in ['.text', '.rodata', '.data']:
        run(['objcopy', '--dump-section', sec + '=' + str(O / (label + sec)), exe], 'dump-' + label + sec)
for sec in ['.text', '.rodata', '.data']:
    assert (O / ('parent' + sec)).read_bytes() == (O / ('candidate' + sec)).read_bytes(), sec
assert sections['parent']['.bss'] == sections['candidate']['.bss']

errors = runpy.run_path(str(R / 'tools/build.py'))['mmio_check']()
assert not errors, errors
run(['python3', 'tools/u43b/qualify_2a4.py', '--out', O / 'retained'], 'retained-gates')
retained = json.loads((O / 'retained/results.json').read_text())
result = {'parent': P, 'status': 'PASS_LOADER_CONTEXT_FIX_HOST_ONLY', 'tests': results,
          'loader_independent_syntax': 'PASS; implicit declarations are errors',
          'loader_parent_negative': 'FAIL as required: SM_MIDI_REJECT only',
          'loader_context_equivalence': True, 'application_strict_inherited_errors': failures,
          'application_producer_fence': 'UNCHANGED; real producer fixture strict sanitizer and implicit-error checks pass',
          'include_audit_roots': len(audit), 'include_audit_limit': 'Conservative quoted include graph, not every configuration compiled',
          'uac_contexts': 2, 'default_off_sections_identical': ['.text', '.rodata', '.data'],
          'default_off_bss_identical': True, 'native_section_delta': {k: sections['candidate'].get(k, 0) - sections['parent'].get(k, 0) for k in ['.text', '.rodata', '.data', '.bss']},
          'pcm_pairs': len(retained['pcm']), 'retained': retained,
          'sample_writes_enabled': False, 'physical_nor_operations': 0,
          'target': 'PENDING independent Codespaces build; no PI32V2 qualification',
          'new_production_state_bytes': 0}
(O / 'results.json').write_text(json.dumps(result, indent=2) + '\n')
print(json.dumps({k: v for k, v in result.items() if k != 'retained'}, indent=2))
