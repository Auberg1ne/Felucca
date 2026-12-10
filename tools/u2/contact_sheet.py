#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Convert real LCD-bus RGB565 captures, not generated UI concepts. Private review."""
import argparse,pathlib,struct,json,hashlib
from PIL import Image,ImageDraw
p=argparse.ArgumentParser();p.add_argument('--evidence',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();o=a.out;assert not o.exists();o.mkdir(parents=True)
for name in ['parent','on']:
 d=o/name;d.mkdir()
 for f in (a.evidence/name/'screens').glob('*.rgb565'):
  # host_screen retains LCD wire byte order, not host uint16 byte order.
  v=struct.unpack('>57600H',f.read_bytes());im=Image.new('RGB',(240,240));im.putdata([((x>>11)*255//31,((x>>5)&63)*255//63,(x&31)*255//31) for x in v]);im.save(d/(f.stem+'.png'))
labels={f'page-{line.split(chr(9))[0].zfill(2)}':line.split('\t')[1] for line in (a.evidence/'on/screens/coverage.tsv').read_text().splitlines()};files=sorted((o/'on').glob('*.png'));sheet=Image.new('RGB',(1500,((len(files)+5)//6)*270),(33,28,24));draw=ImageDraw.Draw(sheet)
for i,f in enumerate(files):
 x=i%6*250;y=i//6*270;sheet.paste(Image.open(f),(x,y+20));draw.text((x+4,y+3),labels.get(f.stem,f.stem),fill=(228,212,181))
sheet.save(o/'all-contexts.jpg',quality=90)
keys=['home','grain-ch1-type0','grain-ch1-type1','grain-ch1-type2','grain-ch1-type3','settings'];sheet=Image.new('RGB',(1440,504),(33,28,24));draw=ImageDraw.Draw(sheet)
for i,k in enumerate(keys):
 for row,name in enumerate(['parent','on']):
  sheet.paste(Image.open(o/name/(k+'.png')),(i*240,row*252+12));draw.text((i*240+3,row*252),f'{name}: {k}',fill=(228,212,181))
sheet.save(o/'before-after.jpg',quality=92)
(o/'manifest.json').write_text(json.dumps({'actual_contexts':len(files),'byte_order':'RGB565 LCD bus big-endian','private_artwork_review':True,'files':{str(f.relative_to(o)):hashlib.sha256(f.read_bytes()).hexdigest() for f in o.rglob('*') if f.is_file()}},indent=2)+'\n')
print('Captured actual contexts:',len(files))
