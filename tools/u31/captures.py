#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,argparse,struct,json,hashlib
from PIL import Image,ImageDraw
p=argparse.ArgumentParser();p.add_argument('--evidence',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();o=a.out;assert not o.exists();o.mkdir(parents=True)
for f in (a.evidence/'on/screens').glob('*.rgb565'):
 v=struct.unpack('>57600H',f.read_bytes());im=Image.new('RGB',(240,240));im.putdata([((x>>11)*255//31,((x>>5)&63)*255//63,(x&31)*255//31) for x in v]);im.save(o/(f.stem+'.png'))
def sheet(name,files,columns):
 im=Image.new('RGB',(columns*240,((len(files)+columns-1)//columns)*264),(33,28,24));d=ImageDraw.Draw(im)
 for i,f in enumerate(files):
  x=i%columns*240;y=i//columns*264;im.paste(Image.open(f),(x,y+24));d.text((x+4,y+5),f.stem,fill=(228,212,181))
 im.save(o/name,quality=92)
files=sorted(o.glob('*.png'));sheet('fx-overview.jpg',files,5)
sheet('insert-family.jpg',[f for f in files if f.stem.startswith('insert-')],3)
sheet('shared-buses.jpg',[f for f in files if f.stem.startswith(('global-','reverb-'))],4)
sheet('signal-scope.jpg',[o/n for n in ['track-overview.png','insert-5.png','slicer-1.png','global-0-1.png','reverb-2.png','global-2-1.png','grain-filter-independent.png']],4)
(o/'manifest.json').write_text(json.dumps({'kind':'actual native240x240 firmware rendering, not concepts','scope':'COFFEE id10, NATIVE_LAB=1; fixture snapshots, not physical measurements','png_count':len(files),'consistent_fixture':'per case reset; DIST64 CHO32 DLY48 REV56, INSERT MIX80 with descriptor defaults; globals GP defaults; GRAIN cutoff-25 resonance64. Explicit min/max and bypass files separately named.','type_order':['OFF','SOFT','HARD','FOLD','FUZZ','CRUSH','PHASR','FLANG','CHOR'],'models':'static parameter schematics; reused slicer step indicator reads existing fixture state; SET OFF and MIX0 are requested settings, not measured tail completion','files':{f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in o.iterdir() if f.is_file()}},indent=2)+'\n');print(len(files),'lossless PNGs, overview, insert, shared-bus and signal-scope sheets')
