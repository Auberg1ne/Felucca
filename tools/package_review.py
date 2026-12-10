#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Package the committed source-only review. Never uploads or overwrites."""
import argparse,pathlib,subprocess,json,zipfile,io,hashlib
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1]
def git(*args):return subprocess.check_output(['git',*args],cwd=r,text=True).strip()
assert not git('status','--porcelain'),'commit qualified source first'
sha=git('rev-parse','HEAD');name='COFFEE-GRAINS-LABORATORY-'+sha[:12]+'-OFFLINE';a.out.mkdir(parents=True,exist_ok=True);target=a.out/(name+'.zip');assert not target.exists()
raw=subprocess.check_output(['git','archive','--format=zip','HEAD'],cwd=r)
with zipfile.ZipFile(io.BytesIO(raw)) as z,zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED) as out:
 for f in z.infolist():
  assert not f.filename.lower().endswith(('.wasm','.wav','.adpcm','.fwsc','.bin','.elf','.flac','.mp3','.ogg'))
  info=zipfile.ZipInfo(name+'/'+f.filename,f.date_time);info.external_attr=f.external_attr;info.create_system=f.create_system;info.compress_type=zipfile.ZIP_DEFLATED
  out.writestr(info,z.read(f))
 out.writestr(name+'/PACKAGE-IDENTITY.json',json.dumps({'source_commit':sha,'parent':'c466a8e17759e86b519c3c3949c249cdd7738637','scope':'offline silent editor visual candidate','native_images':'concepts, not firmware','published':False},indent=2))
with zipfile.ZipFile(target) as z:assert z.testzip() is None
h=hashlib.sha256(target.read_bytes()).hexdigest();target.with_suffix('.zip.sha256').write_text(h+'  '+target.name+'\n');print(json.dumps({'archive':str(target),'sha256':h,'bytes':target.stat().st_size,'source_commit':sha},indent=2))
