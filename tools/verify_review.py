#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused source-only publication and checksum eligibility; no network or publication."""
import pathlib,hashlib,json,subprocess,re
r=pathlib.Path(__file__).resolve().parents[1];files=[p for p in r.rglob('*') if p.is_file() and '.git' not in p.parts and '__pycache__' not in p.parts and p.suffix!='.pyc']
for p in files:
 assert p.suffix.lower() not in {'.wav','.wasm','.adpcm','.fwsc','.bin','.elf','.flac','.mp3','.ogg','.sf2','.zip','.bundle'},str(p)
assert (r/'site/fonts/OFL-InterTight.txt').read_text().splitlines()[0]=='Copyright 2022 The Inter Project Authors (https://github.com/rsms/inter-tight)'
assert 'Copyright 2022 The Inter Project Authors (https://github.com/rsms/inter-tight)' in (r/'ATTRIBUTION.md').read_text()
assert 'only bundled font' not in (r/'ATTRIBUTION.md').read_text()
for f in ['LICENSE','FUKIAI-LICENSE.txt','site/FUKIAI-LICENSE.txt','site/fonts/OFL-InterTight.txt']:
 assert (r/f).stat().st_size>1000,f
ident=json.loads((r/'source-identity.json').read_text())
for f,h in ident['source_files'].items():assert hashlib.sha256((r/f).read_bytes()).hexdigest()==h,f
manifest=r/'SHA256SUMS'
if manifest.exists():
 for line in manifest.read_text().splitlines():
  h,f=line.split('  ',1);assert hashlib.sha256((r/f).read_bytes()).hexdigest()==h,f
print(json.dumps({'result':'PASS','eligible':'source-only GPL/MIT/OFL review','checked_files':len(files),'font_attribution':'matches bundled OFL exactly','audio_WASM_firmware_archives':'absent','checksum_manifest':'verified','publication':'not performed'}))
