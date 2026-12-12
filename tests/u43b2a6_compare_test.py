#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Synthetic comparator tests only, not a second FM1 target build."""
import json
import pathlib
import subprocess
import tempfile

R = pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='u43b2a6-compare-') as name:
    root = pathlib.Path(name)
    first, second = root / 'first', root / 'second'
    files = ['felucca.bin', 'felucca.elf', 'felucca.fwsc', 'loader/loader.bin', 'loader/loader.elf', 'loader/ota.bin', 'gen/mock.h']
    for folder in [first, second]:
        for file in files:
            path = folder / file
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(bytes(range(64)))
    def run(label, expected):
        out = root / label
        q = subprocess.run(['python3', str(R / 'tools/u43b/compare_target_builds.py'), '--first', str(first), '--second', str(second), '--out', str(out)], capture_output=True, text=True)
        assert q.returncode == expected, (label, q.stderr)
        return json.loads((out / 'comparison.json').read_text())
    assert run('identical', 0)['status'] == 'BYTE_IDENTICAL_FILES_ONLY'
    (second / 'felucca.bin').write_bytes(b'X' + bytes(range(1,64)))
    report = run('changed', 2)
    assert report['files']['felucca.bin']['first_64_spans_half_open'] == [[0, 1]]
    assert report['ignored_bytes'] == 0
    (second / 'felucca.bin').write_bytes(bytes(range(64)) + b'X')
    assert run('length', 2)['files']['felucca.bin']['first_64_spans_half_open'] == [[64, 65]]
    (second / 'felucca.bin').write_bytes(bytes(range(64)))
    (second / 'gen/mock.h').write_bytes(b'changed source asset')
    assert run('headers', 2)['status'] == 'DIFFERENT_REVIEW_REQUIRED'
print('Comparator: exact/byte/length/header scenarios PASS; no date masking or target qualification')
