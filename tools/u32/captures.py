#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,argparse,struct,json,hashlib
from PIL import Image,ImageDraw
p=argparse.ArgumentParser();p.add_argument('--evidence',required=True,type=pathlib.Path);p.add_argument('--tracks',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();o=a.out;assert not o.exists();o.mkdir(parents=True)
for folder in [a.evidence/'on/screens',a.tracks/'screens']:
 for f in folder.glob('*.rgb565'):
  v=struct.unpack('>57600H',f.read_bytes());im=Image.new('RGB',(240,240));im.putdata([((x>>11)*255//31,((x>>5)&63)*255//63,(x&31)*255//31) for x in v]);im.save(o/(f.stem+'.png'))
def sheet(name,files,columns):
 im=Image.new('RGB',(columns*240,((len(files)+columns-1)//columns)*264),(33,28,24));d=ImageDraw.Draw(im)
 for i,f in enumerate(files):
  x=i%columns*240;y=i//columns*264;im.paste(Image.open(f),(x,y+24));d.text((x+4,y+5),f.stem,fill=(228,212,181))
 im.save(o/name,quality=92)
files=sorted(o.glob('*.png'));sheet('storm-overview.jpg',files,6)
sheet('performance-conductor.jpg',[f for f in files if f.stem.startswith(('page-24','page-25','page-26','page-28','page-29','page-30','page-31','gesture-','focus-','conductor-','links-','relation-','storm-hold','selected-track-'))],4)
sheet('memory-morph.jpg',[f for f in files if f.stem.startswith(('page-32','page-33','memory-','morph-'))],3)
sheet('sequence-step.jpg',[f for f in files if f.stem.startswith(('page-34','page-35','score-','step-'))],4)
sheet('runtime-states.jpg',[f for f in files if f.stem.startswith('storm-state-')],3)
manifest={'kind':'actual native 240x240 firmware renderer captures, not concepts','scope':'COFFEE ID10 LAB enabled; controlled foreground snapshots, not physical telemetry','fixture':'same base desired mask15 energy80 link32/56/80/104, PLAYING confirmed, explicit override states in named files; selected-track files masks1/2/4/8','png_count':len(files),'pages':dict(zip(range(24,36),['STORM','LINKS1','LINKS2','INFO','RELATION','FOCUS','CONDUCTOR','GESTURES','MEMORY','MORPH','SEQUENCE','STEP EDIT'])),'pngs':{f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in files}}
(o/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print(len(files),'actual PNGs and five contact sheets')
