#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Verify untouched S1 stereo masters; deterministically derive full-length mono.
No normalization, trimming, fades, tuning, resampling or new audio codec.
Firmware rate conversion and IMA encoding remain tools/gen_samples.py's job.
"""
import hashlib,json,pathlib,struct,wave,sys
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from sampleio import read_any_wav
ROOT=pathlib.Path(__file__).resolve().parents[1]
ORDER=['CELLO.wav','GTR.wav','HIT.wav','ORCH.wav','PIANO.wav']
def require(ok,message):
 if not ok:raise ValueError(message)
def prepare(verify=False):
 masters=ROOT/'assets/coffee-grains-s1-masters';out=ROOT/'assets/coffee-grains-factory'
 rows=json.loads((masters/'manifest.json').read_text());require([x['file'] for x in rows]==ORDER and [x['slot'] for x in rows]==list(range(1,6)),'source manifest order mismatch')
 # Verify every supplied source hash before converting or writing any asset.
 for m in rows:require(hashlib.sha256((masters/m['file']).read_bytes()).hexdigest()==m['sha256'],'source hash mismatch: '+m['file'])
 result=[]
 for m in rows:
  src=masters/m['file'];require(hashlib.sha256(src.read_bytes()).hexdigest()==m['sha256'],'source hash mismatch: '+str(src))
  with wave.open(str(src)) as w:
   require((w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getcomptype())==(2,2,44100,'NONE'),'unsupported source format');n=w.getnframes();raw=w.readframes(n);require(len(raw)==n*4,'truncated source')
  sr,x=read_any_wav(src);require(sr==44100 and len(x)==n,'source frame mismatch')
  pcm=struct.pack('<%dh'%n,*(int(round(v*32768)) for v in x))
  # wave writes a canonical PCM header; build the same bytes in memory.
  import io
  b=io.BytesIO()
  with wave.open(b,'wb') as w:w.setparams((1,2,44100,n,'NONE','not compressed'));w.writeframes(pcm)
  encoded=b.getvalue();dst=out/m['file']
  if verify:require(dst.read_bytes()==encoded,'mono derivative mismatch: '+str(dst))
  else:dst.write_bytes(encoded)
  result.append({'slot':m['slot'],'file':m['file'],'sha256':hashlib.sha256(encoded).hexdigest(),'frames':n,'master_sha256':m['sha256']})
 manifest=json.dumps(result,indent=2)+'\n'
 if verify:require((out/'manifest.json').read_text()==manifest,'derivative manifest mismatch')
 else:(out/'manifest.json').write_text(manifest)
 return result
if __name__=='__main__':print(json.dumps(prepare('--verify' in sys.argv),indent=2))
