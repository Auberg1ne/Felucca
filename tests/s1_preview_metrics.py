#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Wrap actual C decoder output, independently verify IMA, record level/quality."""
import argparse,pathlib,json,sys,struct,wave,math,hashlib
p=argparse.ArgumentParser();p.add_argument('--decoded-dir',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];sys.path.insert(0,str(r/'tools'))
import sampleio as s
rows=[]
for m in json.loads((r/'assets/coffee-grains-factory/manifest.json').read_text()):
 sr,x=s.read_any_wav(r/'assets/coffee-grains-s1-masters'/m['file']);mono=[int(round(v*32768)) for v in x];rs=[int(round(v)) for v in s.resample(mono,sr,22050)];enc,_=s.ima_encode(rs,len(rs));raw=(a.decoded_dir/(pathlib.Path(m['file']).stem+'.raw')).read_bytes();decoded=struct.unpack('<%dh'%(len(raw)//2),raw);assert len(decoded)==len(rs)
 pred=idx=0;ref=[]
 for n in range(len(rs)):
  code=enc[n//2]>>(4*(n%2))&15;step=s.IMA_STEP[idx];d=(step>>3)+(step if code&4 else 0)+((step>>1) if code&2 else 0)+((step>>2) if code&1 else 0);pred=max(-32768,min(32767,pred+(-d if code&8 else d)));idx=max(0,min(88,idx+s.IMA_IDX[code&7]));ref.append(pred)
 assert list(decoded)==ref
 dest=r/'docs/coffee-grains-s1-previews'/m['file'];dest.parent.mkdir(exist_ok=True)
 with wave.open(str(dest),'wb') as w:w.setparams((1,2,22050,len(decoded),'NONE','not compressed'));w.writeframes(raw)
 energy=sum(v*v for v in rs);error=sum((v-w)**2 for v,w in zip(rs,decoded));rms=lambda v:math.sqrt(sum(x*x for x in v)/len(v))
 row={'file':m['file'],'frames':len(rs),'sample_rate':22050,'pcm_sha256':hashlib.sha256(raw).hexdigest(),'wav_sha256':hashlib.sha256(dest.read_bytes()).hexdigest(),'decoded_peak':max(map(abs,decoded)),'decoded_rms':rms(decoded),'decoded_rail_samples':sum(abs(v)>=32767 for v in decoded),'ima_snr_db':10*math.log10(energy/error) if error else None,'decoded_first_last':[decoded[0],decoded[-1]],'max_adjacent_delta':max(abs(b-a) for a,b in zip(decoded,decoded[1:]))}
 # Spectral observation only: the existing box/linear resampler is unchanged.
 try:
  import numpy as np
  f=np.fft.rfft(np.asarray(mono,dtype=float));e=np.abs(f)**2;row['master_energy_above_11025_fraction']=float(e[len(e)//2:].sum()/e.sum())
 except ImportError:row['master_energy_above_11025_fraction']=None
 rows.append(row)
a.out.write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows,indent=2))
