#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read existing private target evidence; no build, firmware or NOR operation."""
import pathlib,subprocess,hashlib,tarfile,tempfile,os,re,json,argparse
p=argparse.ArgumentParser();p.add_argument('--repo',required=True,type=pathlib.Path);a=p.parse_args();R=a.repo.resolve()
archive=pathlib.Path('/workspaces/CG-PRIVATE-OTA1-mn9sgm/build-A.tar.gz')
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(1048576),b''):h.update(b)
 return h.hexdigest()
assert sha(archive)=='c18c7b7e57752ff3d1bb954d866f5ab7d81bf4be99ebd2f60accfa776498b420'
O=pathlib.Path(tempfile.mkdtemp(prefix='CG-sprite-retention-',dir='/tmp'))
with tarfile.open(archive,'r:gz') as t:
 for rel in ['source/build/felucca.elf','source/build/felucca.bin']:
  candidates=[m for m in t.getmembers() if str(pathlib.PurePosixPath(m.name))==rel]
  assert len(candidates)==1 and candidates[0].isfile() and candidates[0].size<2*1024**2
  (O/pathlib.Path(rel).name).write_bytes(t.extractfile(candidates[0]).read())
assert sha(O/'felucca.bin')=='21af01d85e046e0feb839083f30ca577fddd730a87b57b9e859b92ea4e146c09'
symbols=subprocess.check_output([os.environ['JIELI_TOOLCHAIN']+'/common/bin/objdump','-t',str(O/'felucca.elf')],text=True)
(O/'symbols.txt').write_text(symbols)
rows=[line for line in symbols.splitlines() if re.search(r'HOME_SPRITE|scientist_sprite|draw_scientists_home|ui_lab_home_field',line)]
h=subprocess.check_output(['git','show','a0e7a3df89d1fe4ace20057bae38f5b2efe53caa:assets/home-scientists/home_sprites.h'],cwd=R)
assert hashlib.sha256(h).hexdigest()=='5b48f18f1436f6a818e5e15723c37510edb1151a06ada7e518912136f40f4782'
text=h.decode();raw=(O/'felucca.bin').read_bytes();patterns={}
for name,width in [('HOME_SPRITE_DATA',1),('HOME_SPRITE_PALETTE',2),('HOME_SPRITE_OFFSETS',4)]:
 vals=list(map(int,re.search(name+r'\[\d+\] = \{(.*?)\};',text,re.S)[1].replace('\n','').replace(' ','').strip(',').split(',')))
 pattern=b''.join(v.to_bytes(width,'little') for v in vals);patterns[name]={'source_bytes':len(pattern),'application_occurrences':raw.count(pattern),'first_application_offset':raw.find(pattern)}
result={'source':'a0e7a3df89d1fe4ace20057bae38f5b2efe53caa','matching_target_symbol_rows':rows,'exact_asset_byte_patterns':patterns,'interpretation':'Named target sizes and exact byte matches are retention evidence; absence of a name alone is not proof of elimination. Incremental restored-HOME cost still requires an enabled/off target link.','private_reports':str(O)}
(O/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
assert sha(archive)=='c18c7b7e57752ff3d1bb954d866f5ab7d81bf4be99ebd2f60accfa776498b420'
