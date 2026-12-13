#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read-only, lossless encoded-data investigation; no asset files are replaced."""
import pathlib,re,json,hashlib
R=pathlib.Path(__file__).resolve().parents[2];h=(R/'assets/home-scientists/home_sprites.h').read_text()
def arr(n):return list(map(int,re.search(n+r'\[\d+\] = \{(.*?)\};',h,re.S)[1].replace('\n','').replace(' ','').strip(',').split(',')))
pal,offsets,data=map(arr,['HOME_SPRITE_PALETTE','HOME_SPRITE_OFFSETS','HOME_SPRITE_DATA'])
def decode(blob):
 p=0;out=[]
 while p<len(blob):
  t=blob[p];p+=1;n=(t&127)+1
  if t&128:out.extend([blob[p]]*n);p+=1
  else:out.extend(blob[p:p+n]);p+=n
 assert p==len(blob) and len(out)==5040
 return out
def encode(p):
 n=len(p);cost=[0]*(n+1);choice=[None]*n
 for i in range(n-1,-1,-1):
  best=(10**9,0,False)
  for count in range(1,min(128,n-i)+1):
   v=1+count+cost[i+count]
   if v<best[0]:best=(v,count,False)
  same=1
  while same<128 and i+same<n and p[i+same]==p[i]:same+=1
  for count in range(2,same+1):
   v=2+cost[i+count]
   if v<best[0]:best=(v,count,True)
  cost[i]=best[0];choice[i]=best[1:]
 out=bytearray();i=0
 while i<n:
  count,repeat=choice[i];out.append((count-1)|(128 if repeat else 0));out.extend([p[i]] if repeat else p[i:i+count]);i+=count
 assert decode(out)==p;return out
images=[decode(data[a:b]) for a,b in zip(offsets,offsets[1:])]
unique=list(dict.fromkeys(pal));mapping={c:i for i,c in enumerate(unique)};encoded=[]
for image in images:
 pixels=[mapping[pal[i]] for i in image];blob=encode(pixels)
 assert [unique[i] for i in decode(blob)]==[pal[i] for i in image]
 encoded.append(blob)
print(json.dumps({'status':'LOSSLESS_DATA_INVESTIGATION_ONLY','existing_asset_bytes':len(data)+512+52,'existing_stream_bytes':len(data),'unique_rgb565_colors':len(unique),'candidate_same_RLE_format':{'palette_bytes':2*len(unique),'offset_bytes':52,'stream_bytes':sum(map(len,encoded)),'total_data_bytes':2*len(unique)+52+sum(map(len,encoded)),'all_12_RGB565_frames_exact':True,'decoder_changes_required':False,'installed':False},'source_header_sha256':hashlib.sha256(h.encode()).hexdigest(),'measured_target_savings':None,'note':'No originals replaced; payload totals exclude linker padding/code and are not linked FM1 costs.'},indent=2))
