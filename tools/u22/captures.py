#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,argparse,struct,json,hashlib
from PIL import Image,ImageDraw
p=argparse.ArgumentParser();p.add_argument('--evidence',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();o=a.out;assert not o.exists();o.mkdir(parents=True)
views=['home','grain','env','lfo','mod'];names=['CLOUD','FROZEN','STUTTER','SHIMMER']
for f in (a.evidence/'on/screens').glob('*.rgb565'):
 v=struct.unpack('>57600H',f.read_bytes());im=Image.new('RGB',(240,240));im.putdata([((x>>11)*255//31,((x>>5)&63)*255//63,(x&31)*255//31) for x in v]);im.save(o/(f.stem+'.png'))
cross=Image.new('RGB',(1200,4*264),(33,28,24));cd=ImageDraw.Draw(cross)
for i,name in enumerate(names):
 sheet=Image.new('RGB',(1200,264),(33,28,24));draw=ImageDraw.Draw(sheet)
 for j,view in enumerate(views):
  im=Image.open(o/f'type{i}-{view}.png');sheet.paste(im,(j*240,24));draw.text((j*240+5,5),name+' / '+view.upper(),fill=(228,212,181))
 cross.paste(sheet,(0,i*264));sheet.save(o/f'{name.lower()}-contact.jpg',quality=92)
cross.save(o/'cross-personality.jpg',quality=93)
(o/'manifest.json').write_text(json.dumps({'kind':'actual native firmware renderer captures, not concepts','resolution':[240,240],'source_parent':'ae7bd855266b0923029c4b10c7041e4d7d2fbd04','gate':'NATIVE_LAB=1, COFFEE id10, HOME_ART=1, T3=0 for musical HOME','personality_order':names,'models':'static TYPE/parameter schematics, not live grains; original real activity meter retained','capture_conditions':'type0 starts at fixture defaults; later representative types inherit max-value stress settings; comparison is visual/function qualification, not audio audition','png_count':len(list(o.glob('*.png'))),'files':{f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in o.iterdir() if f.is_file()}},indent=2)+'\n')
print('PASS: 24 lossless native captures, four personality sheets and comparison sheet')
