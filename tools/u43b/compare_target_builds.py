#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read-only byte comparison, NOT source/CRC/hardware qualification.
No date/offset masking. A difference always requires independent review.
"""
import argparse
import hashlib
import json
import pathlib

p = argparse.ArgumentParser()
p.add_argument('--first', required=True, type=pathlib.Path, help='first actual build directory')
p.add_argument('--second', required=True, type=pathlib.Path, help='second fresh actual build directory')
p.add_argument('--out', required=True, type=pathlib.Path, help='new external output directory')
a = p.parse_args()
first, second, out = a.first.resolve(), a.second.resolve(), a.out.resolve()
assert first != second and not out.exists()
assert not out.is_relative_to(first) and not out.is_relative_to(second)
out.mkdir(parents=True)
required = ['felucca.bin', 'felucca.elf', 'felucca.fwsc', 'loader/loader.bin', 'loader/loader.elf', 'loader/ota.bin']
result = {}
all_equal = True
for name in required:
    x, y = (first / name).read_bytes(), (second / name).read_bytes()
    spans = []
    count = 0
    begin = None
    for i in range(max(len(x), len(y))):
        different = i >= len(x) or i >= len(y) or x[i] != y[i]
        if different:
            count += 1
            if begin is None:
                begin = i
        elif begin is not None:
            spans.append([begin, i])
            begin = None
    if begin is not None:
        spans.append([begin, max(len(x), len(y))])
    equal = x == y
    all_equal &= equal
    result[name] = {'equal': equal, 'first_bytes': len(x), 'second_bytes': len(y),
                    'first_sha256': hashlib.sha256(x).hexdigest(),
                    'second_sha256': hashlib.sha256(y).hexdigest(),
                    'differing_positions': count, 'span_count': len(spans),
                    'first_64_spans_half_open': spans[:64]}
headers = []
for root in [first, second]:
    headers.append({str(x.relative_to(root)): hashlib.sha256(x.read_bytes()).hexdigest()
                    for x in sorted((root / 'gen').glob('*.h'))})
assert headers[0] and headers[1], 'Missing generated header evidence'
all_equal &= headers[0] == headers[1]
report = {'status': 'BYTE_IDENTICAL_FILES_ONLY' if all_equal else 'DIFFERENT_REVIEW_REQUIRED',
          'files': result, 'generated_headers': headers, 'ignored_bytes': 0,
          'source_profile_dependencies_freshness_crc_physical_qualification': 'SEPARATE_REQUIRED_EVIDENCE'}
(out / 'comparison.json').write_text(json.dumps(report, indent=2) + '\n')
print(report['status'])
raise SystemExit(0 if all_equal else 2)
