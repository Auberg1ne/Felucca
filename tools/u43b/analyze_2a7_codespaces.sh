#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Private, read-only archive analysis. No build, installation or hardware access.
set -euo pipefail
: "${JIELI_TOOLCHAIN:?Set the existing qualified JieLi toolchain root}"
export CG_OBJDUMP="$JIELI_TOOLCHAIN/common/bin/objdump"
test -x "$CG_OBJDUMP"
export CG_PRIVATE=/workspaces/CG-PRIVATE-OTA1-mn9sgm
export CG_ANALYSIS
CG_ANALYSIS=$(mktemp -d /tmp/CG-u43b2a7-analysis.XXXXXX)
python3 - <<'PY'
import hashlib,json,os,pathlib,re,subprocess,tarfile
src=pathlib.Path(os.environ['CG_PRIVATE']);out=pathlib.Path(os.environ['CG_ANALYSIS']);tool=os.environ['CG_OBJDUMP']
pins={'A':'c18c7b7e57752ff3d1bb954d866f5ab7d81bf4be99ebd2f60accfa776498b420','B':'8313d5bb1125985d3f666dbc0fe36569b13cdac40552780f97aa4777385f7104'}
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(1048576),b''):h.update(b)
 return h.hexdigest()
# Validate BOTH archives before extracting either. Originals are never written.
for label,pin in pins.items():
 p=src/f'build-{label}.tar.gz';assert sha(p)==pin,('archive checksum',p)
roots={};results={}
for label in pins:
 dest=out/label;dest.mkdir(mode=0o700)
 with tarfile.open(src/f'build-{label}.tar.gz','r:gz') as t:
  members=t.getmembers();seen=set();total=0
  for m in members:
   p=pathlib.PurePosixPath(m.name)
   assert not p.is_absolute() and '..' not in p.parts,('unsafe path',m.name)
   assert m.isdir() or m.isfile(),('links/special files refused',m.name)
   norm=str(p);assert norm not in seen,('duplicate member',m.name);seen.add(norm)
   total+=m.size
  assert total<=512*1024*1024,('extraction limit',total)
  for m in members:
   p=dest/pathlib.PurePosixPath(m.name)
   if m.isdir():p.mkdir(parents=True,exist_ok=True)
   else:
    p.parent.mkdir(parents=True,exist_ok=True)
    with t.extractfile(m) as f,p.open('xb') as g:
     for b in iter(lambda:f.read(1048576),b''):g.write(b)
 candidates=list(dest.rglob('felucca.bin'))
 assert len(candidates)==1,('ambiguous build root',list(map(str,candidates)))
 root=candidates[0].parent;roots[label]=root
 artifacts=['felucca.bin','felucca.elf','felucca.fwsc','loader/ota.bin','loader/loader.elf','loader/loader.bin']
 hashes={}
 for rel in artifacts:
  p=root/rel;assert p.is_file() and p.stat().st_size>0,('missing artifact',p)
  hashes[rel]={'bytes':p.stat().st_size,'sha256':sha(p)}
 report=out/f'reports-{label}';report.mkdir()
 (report/'artifact-manifest.json').write_text(json.dumps(hashes,indent=2)+'\n')
 headers={str(p.relative_to(root)):sha(p) for p in root.rglob('*.h')}
 assert headers,('no generated headers',root)
 (report/'generated-headers.json').write_text(json.dumps(headers,indent=2)+'\n')
 def dump(name,*args):
  with (report/name).open('w') as f:subprocess.run([tool,*map(str,args)],stdout=f,check=True)
 dump('sections.txt','-h',root/'felucca.elf');dump('symbols.txt','-t',root/'felucca.elf')
 dump('disassembly.txt','-d',root/'felucca.elf')
 dump('ram-disassembly.txt','-d','-j','.ram_text','-j','.c1_text',root/'felucca.elf')
 dump('loader-sections.txt','-h',root/'loader/loader.elf')
 dump('loader-symbols.txt','-t',root/'loader/loader.elf')
 dump('loader-disassembly.txt','-d',root/'loader/loader.elf')
 if (root/'felucca.o').is_file():dump('object-relocations.txt','-r',root/'felucca.o')
 # Preserve raw table and rank sized symbols. Overlapping aliases/inline code
 # mean these entries MUST NOT be summed as independent recoverable savings.
 entries=[]
 for line in (report/'symbols.txt').read_text().splitlines():
  a=line.split()
  if len(a)>=6 and a[-3].startswith('.') and re.fullmatch('[0-9a-fA-F]+',a[-2]):
   size=int(a[-2],16)
   if size:entries.append({'name':a[-1],'section':a[-3],'bytes':size,'kind':'function' if 'F' in a[1:-3] else 'object' if 'O' in a[1:-3] else 'other'})
 entries.sort(key=lambda x:x['bytes'],reverse=True)
 (report/'sized-symbols.json').write_text(json.dumps(entries,indent=2)+'\n')
 ir={}
 for name in ['felucca.ll','felucca_size.ll']:
  p=root/name;assert p.is_file(),('required IR missing',p);ir[name]=sha(p)
  # Analysis index only; full private IR remains in extracted directory.
  lines=p.read_text(errors='replace').splitlines()
  matches=[f'{i+1}: {s}' for i,s in enumerate(lines) if re.search(r'^define |^@.*(?:constant|global)|fm1__p33|fm1_wdt|fl_wait_ready|sm_music_quiet|fsr_enter|fsr_leave',s)]
  (report/(name+'.index.txt')).write_text('\n'.join(matches)+'\n')
 results[label]={'artifacts':hashes,'headers':headers,'ir':ir,'build_root':str(root)}
for rel in results['A']['artifacts']:
 assert results['A']['artifacts'][rel]==results['B']['artifacts'][rel],('artifact differs',rel)
assert results['A']['headers']==results['B']['headers'],'generated headers differ (no masking)'
# IR may embed source paths/dates; report every difference, never normalize.
for name in results['A']['ir']:
 results['A'].setdefault('ir_comparison',{})[name]='IDENTICAL' if results['A']['ir'][name]==results['B']['ir'][name] else 'DIFFERENT_REQUIRES_REVIEW'
for label,pin in pins.items():assert sha(src/f'build-{label}.tar.gz')==pin,'original archive changed'
(out/'results.json').write_text(json.dumps(results,indent=2)+'\n')
print('PASS: archive hashes; six artifacts; all generated headers; originals unchanged.')
print('Private analysis:',out)
print('Matched U3.2 attribution still requires its exact source/engine/profile/compiler/generator identities, ELF, BIN, symbols, IR and generated headers. No savings inferred.')
PY
