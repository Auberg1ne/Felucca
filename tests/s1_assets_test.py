#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read-only full-duration conversion/footprint/provenance proof."""
import argparse,pathlib,os,sys,importlib.util,json,hashlib,wave,struct,math,tempfile,shutil
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];sys.path.insert(0,str(r/'tools'));os.environ['FELUCCA_FACTORY_22K']='1';os.environ['FELUCCA_SLICE']='0'
sys.dont_write_bytecode=True
import gen_samples as g
import prepare_s1_factory as prep
assert len(prep.prepare(True))==5
spec=importlib.util.spec_from_file_location('oldg',str(a.parent_tree/'tools/gen_samples.py'));old=importlib.util.module_from_spec(spec);spec.loader.exec_module(old)
def build(m):
 b=m.Builder()
 for n,k in m.CC0_SETS:
  b.alias_set(m.COFFEE_FACTORY_FILES.get(n,(n,))[0]) if k=='alias' else b.preview_set(n,k)
 return b
ob,nb=build(old),build(g);repeat=build(g);assert nb.header()==repeat.header() and nb.blob==repeat.blob
rows=[]
for src,fi,n in zip([0,2,3,13,14],[0,2,3,5,6],prep.ORDER):
 oz=ob.zones[ob.sets[fi][1]];nz=nb.zones[nb.sets[fi][1]];aligned=lambda z:((z['n']+1)//2+1)//2*2
 with wave.open(str(g.COFFEE_FACTORY/n)) as w:frames=w.getnframes();x=struct.unpack('<%dh'%frames,w.readframes(frames))
 rs=[int(round(v)) for v in g.resample(x,44100,22050)];assert len(rs)==frames//2==nz['n'];enc,_=g.ima_encode(rs,nz['ls']);enc+=b'\0'*(len(enc)%2);assert enc==nb.blob[nz['off']:nz['off']+aligned(nz)]
 assert nz['sr']==22050 and nz['root16']==960 and not nz['looped'] and nz['ls']==nz['le']==len(rs)
 rows.append({'source_id':src,'old_name':ob.sets[fi][0],'new_name':n[:-4],'old_frames':oz['n'],'new_frames':nz['n'],'old_encoded':aligned(oz),'new_encoded':aligned(nz),'payload_bytes':(nz['n']+1)//2,'alignment_bytes':aligned(nz)-(nz['n']+1)//2,'encoded_sha256':hashlib.sha256(enc).hexdigest(),'first_last_resampled':[rs[0],rs[-1]],'peak_resampled':max(map(abs,rs)),'rms_resampled':math.sqrt(sum(v*v for v in rs)/len(rs))})
assert len(ob.blob)==195310 and len(nb.blob)==113468 and nb.sets[0]==nb.sets[1]==nb.sets[4]
# Optional BREAK is independent. Historical audition alias shares factory ID3;
# its content changes intentionally with that ID, not via a second stored stream.
old.GENDIR=g.GENDIR;ob.slice_break();nb.slice_break();assert ob.blob[ob.brk['off']:]==nb.blob[nb.brk['off']:];extra=len(nb.blob)-113468
original=g.COFFEE_FACTORY
with tempfile.TemporaryDirectory() as t:
 g.COFFEE_FACTORY=pathlib.Path(t);shutil.copy(original/'manifest.json',g.COFFEE_FACTORY/'manifest.json');data=bytearray((original/'CELLO.wav').read_bytes());data[-20]^=1;(g.COFFEE_FACTORY/'CELLO.wav').write_bytes(data)
 try:build(g)
 except ValueError as e:assert 'checksum' in str(e)
 else:raise AssertionError('corruption accepted')
g.COFFEE_FACTORY=original
# A bad LAST source must be rejected before the FIRST derivative is written.
original_root=prep.ROOT
with tempfile.TemporaryDirectory() as t:
 prep.ROOT=pathlib.Path(t)
 md=prep.ROOT/'assets/coffee-grains-s1-masters';md.mkdir(parents=True)
 for file in (original_root/'assets/coffee-grains-s1-masters').iterdir():
  if file.is_file():shutil.copy(file,md/file.name)
 dest=prep.ROOT/'assets/coffee-grains-factory';dest.mkdir();(dest/'CELLO.wav').write_bytes(b'UNCHANGED')
 bad=bytearray((md/'PIANO.wav').read_bytes());bad[-1]^=1;(md/'PIANO.wav').write_bytes(bad)
 try:prep.prepare(False)
 except ValueError as e:assert 'source hash mismatch' in str(e)
 else:raise AssertionError('bad master accepted')
 assert (dest/'CELLO.wav').read_bytes()==b'UNCHANGED'
prep.ROOT=original_root
res={'slots':rows,'old_total':195310,'new_total':113468,'reduction':81842,'unchanged_optional_break_bytes':extra,'user_slots':8,'public_user_ids':list(range(5,13)),'factory_ids':[0,2,3,13,14],'aliases':{'1':0,'4':0},'deterministic':True,'corrupt_asset_rejected':True}
a.out.write_text(json.dumps(res,indent=2)+'\n');print(json.dumps(res,indent=2))
