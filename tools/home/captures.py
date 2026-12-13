#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Actual renderer LCD-bus captures; private review, no new artwork."""
import argparse,pathlib,struct,json,hashlib
from PIL import Image,ImageDraw
p=argparse.ArgumentParser();p.add_argument('--evidence',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();O=a.out;assert not O.exists();O.mkdir(parents=True)
for src in sorted((a.evidence/'on').glob('*.rgb565'))+list((a.evidence/'parent').glob('idle.rgb565')):
 values=struct.unpack('>57600H',src.read_bytes());im=Image.new('RGB',(240,240));im.putdata([((x>>11)*255//31,((x>>5)&63)*255//63,(x&31)*255//31) for x in values]);im.save(O/(('before-t3-home' if src.parent.name=='parent' else src.stem)+'.png'))
names=['before-t3-home','idle','independent-three-poses','playing-channel-3','info-diagnostic-entry','diagnostics-unavailable']
sheet=Image.new('RGB',(780,600),'#211c18');d=ImageDraw.Draw(sheet);d.text((12,8),'ACTUAL HOST RENDERER / injected activity / not FM1 hardware evidence',fill='#e4d4b5')
for i,name in enumerate(names):
 x=10+(i%3)*260;y=40+(i//3)*278;sheet.paste(Image.open(O/(name+'.png')),(x,y));d.text((x,y+244),name,fill='#e4d4b5')
sheet.save(O/'contact-sheet.png')
(O/'manifest.json').write_text(json.dumps({'type':'actual native rendering; simulated per-channel publications','byte_order':'RGB565 LCD bus big-endian','private_artwork_review':True,'sha256':{f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in O.glob('*.png')}},indent=2)+'\n')
