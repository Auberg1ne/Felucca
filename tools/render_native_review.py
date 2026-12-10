#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate original source-driven SVG concepts, NOT firmware screenshots.
No external assets, audio, live meters or transport. Run before tests/complete_browser.py.
"""
import pathlib,json,html,math
r=pathlib.Path(__file__).resolve().parents[1];d=json.loads((r/'design/native-page-inventory.json').read_text());colors=json.loads((r/'design/laboratory-tokens.json').read_text())['colors'];rgb=json.loads((r/'design/native-rgb565-reference.json').read_text())
# Quantized RGB565 display reference, expanded to RGB888 for browser preview.
C={k:f'#{((v>>11)&31)*255//31:02x}{((v>>5)&63)*255//63:02x}{(v&31)*255//31:02x}' for k,v in rgb.items()}
out=r/'site/concepts';out.mkdir(exist_ok=True)
def esc(s):return html.escape(str(s))
def render(c):
 parts=[f'<svg xmlns="http://www.w3.org/2000/svg" width="240" height="240" viewBox="0 0 240 240" role="img" aria-label="{esc(c["title"])} static native concept"><style>@font-face{{font-family:Inter;src:url(../fonts/InterTight.ttf)}}text{{font-family:Inter,Arial,sans-serif;fill:{C["cream"]};font-size:11px}}.dim{{fill:{C["muted"]}}}.accent{{fill:{C["teal"]}}}.big{{font-size:18px;font-weight:650}}</style>']
 def rect(x,y,w,h,fill='panel',stroke=None,rx=0):parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{C.get(fill,fill)}"'+(f' stroke="{C.get(stroke,stroke)}"' if stroke else '')+'/>')
 def text(x,y,s,cls='',anchor='start'):parts.append(f'<text x="{x}" y="{y}" class="{cls}" text-anchor="{anchor}">{esc(s)}</text>')
 def path(s,color='teal',width=1):parts.append(f'<path d="{s}" fill="none" stroke="{C.get(color,color)}" stroke-width="{width}"/>')
 def circle(x,y,rad,fill='well',stroke='teal'):parts.append(f'<circle cx="{x}" cy="{y}" r="{rad}" fill="{C[fill]}" stroke="{C[stroke]}"/>')
 rect(0,0,240,240,'roast');rect(0,0,240,25,'lab');text(8,17,'COFFEE GRAINS');text(232,17,'MASTER / REF' if c['title'].startswith(('DLY','REVERB','CHORUS')) else 'GLOBAL / REF' if c['group'] in ['storm','home'] or c['id'].startswith(('menu-','system-')) else 'CH1 / REF',anchor='end');text(8,42,c['title']);text(232,57,c['state'],'accent',anchor='end')
 y0=66
 if c['group']=='diagnostic':
  # Fourteen-row engineering readout, preserving source row labels and unavailable semantics.
  rect(0,0,240,240,'roast')
  for i,row in enumerate(c['rows']):text(8,13+i*16,row[0]);text(232,13+i*16,'' if i==0 else 'WAIT' if i==1 else 'INVALID' if row[0]=='FULL BOUND' else 'UNQUALIFIED' if row[0]=='IRQ STATUS' else 'N/A','accent','end')
 elif c['group']=='home':
  for i,(x,y) in enumerate([(10,62),(125,62),(10,119),(125,119)]):
   rect(x,y,104,51,'panel','line',4);text(x+7,y+16,'CH'+str(i+1));circle(x+80,y+24,14,'well',['cloud','frozen','stutter','shimmer'][i]);path(f'M{x+75} {y+30}v-13h10v13Z',['cloud','frozen','stutter','shimmer'][i]);text(x+7,y+35,['CLOUD','FROZEN','STUTTER','SHIMMER'][i],'dim')
  text(120,187,'ILLUSTRATIVE LABORATORY','dim','middle')
 elif c['group']=='confirmation':
  rect(12,75,216,90,'panel','amber',6);text(120,103,'! CONFIRM ACTION','accent','middle');text(120,128,'OCT− NO     /     OCT+ YES',anchor='middle');text(120,149,'NO NEW KNOB ASSIGNMENT','dim','middle')
 elif c['title']=='CALIBRATION':
  text(120,85,'TEACH EACH BUTTON AND KNOB','dim','middle');text(120,116,c['state'],'big','middle');text(120,146,'KNOB 1' if c['state']=='TURN RIGHT' else 'HOME','accent','middle');text(120,177,'ANY KEY: CANCEL','dim','middle')
 elif c['id']=='system-info':
  for i,name in enumerate(['FIRMWARE','USB','CPU']):text(16,87+i*28,name);text(222,87+i*28,'REFERENCE' if i==0 else 'N/A','accent','end')
  text(120,178,'OCT− BACK / HOME CLOSE','dim','middle')
 elif c['id']=='system-about':
  text(14,79,'FELUCCA / COFFEE GRAINS');text(14,101,'(C) 2026 Leo Kuroshita','dim');text(14,121,'Hügelton Instruments','dim');text(14,141,'GPL-3.0-only','accent');text(14,168,'PRESETS SCROLL / OCT− BACK','dim')
 elif c['state']=='NAME':
  rect(12,75,216,34,'well','teal',3);text(22,98,'COFFEE LAB_','big');text(12,136,'KEYS ABC / 123 • 12 CHAR MAX','dim');text(12,164,'OCT− CANCEL / OCT+ WRITE','dim')
 elif c['title']=='STORM INFO':
  for i,row in enumerate(c['rows']):text(12,76+i*23,row[0],'dim')
 elif c['group']=='storm':
  if c['title']=='CONDUCTOR':
   for i,(label,v) in enumerate(zip(['ENERGY','MOTION','CHAOS','SPACE'],[64,24,12,32])):
    x=18+i*56;rect(x,72,35,74,'well','line',3);rect(x+4,142-v//2,27,v//2,'teal' if i%2==0 else 'caramel',rx=2);text(x+17,165,str(v),anchor='middle')
   text(120,182,'STATIC VALUES / 0–127','dim','middle')
  elif c['title']=='FOCUS':
   for i,v in enumerate([80,64,48,64]):
    y=72+i*25;text(12,y+11,'G'+str(i+1));rect(40,y,140,12,'well','line',2);rect(40,y,140*v//127,12,'teal',rx=2);text(222,y+11,str(v),'accent','end')
   text(120,181,'STATIC INFLUENCE / NOT LEVEL','dim','middle')
  elif c['title']=='RELATION':
   circle(48,108,25,'lab');circle(191,108,25,'lab');text(48,112,'G1',anchor='middle');text(191,112,'G2',anchor='middle');path('M76 108H163L155 103M163 108L155 113','teal',2);text(120,86,'FOLLOW',anchor='middle');text(120,145,'INTERVAL +7','accent','middle');text(120,173,'LINK TO IS READ-ONLY','dim','middle')
  elif c['title']=='GESTURES':
   state=c['state'] if c['state'] in ['GATHER','SCATTER','RISE','SUSPEND','BREAK','DISSOLVE'] else 'GATHER'
   for i in range(32):
    angle=i*2.399;rad=12+i*.8
    x=120+math.cos(angle)*rad;y=117+math.sin(angle)*rad
    if state=='SCATTER':x=120+math.cos(angle)*(35+i*.9);y=117+math.sin(angle)*(30+i*.5)
    if state=='RISE':x=35+i*5.4;y=145-i*1.6+math.sin(i)*7
    if state=='SUSPEND':x=25+i*6;y=111+math.sin(i*.6)*5
    if state=='BREAK':x=32+(i%8)*23;y=84+(i//8)*18
    if state=='DISSOLVE':x=25+(i*47)%192;y=77+(i*23)%74
    circle(x,y,1 if state=='DISSOLVE' else 2,'caramel','caramel')
   text(120,172,'GESTURE SCHEMATIC / NO ACTIVITY','dim','middle')
  elif c['title']=='STEP EDIT':
   action=c['state'] if c['state']!='STATIC' else 'MORPH'
   rect(14,72,212,34,'lab','teal',3);text(25,94,'STEP 1 / '+action)
   text(20,130,'A → B' if action=='MORPH' else 'MEMORY A' if action=='RECALL' else 'GATHER' if action=='GESTURE' else 'NO ARGUMENT','accent')
   text(20,154,'SECONDS 4' if action!='EMPTY' else 'NO DURATION','dim');text(20,176,'EDITS APPLY TO NEXT START','dim')
  elif c['title'] in ['MEMORY','SEQUENCE','MORPH']:
   n=8 if c['title']=='SEQUENCE' else 4;w=208/n
   for i in range(n):rect(13+i*w,70,w-5,38,'lab' if i==0 else 'well','teal' if i==0 else 'line',3);text(13+i*w+(w-5)/2,94,str(i+1) if n==8 else 'ABCD'[i],anchor='middle')
   if c['title']=='MORPH':path('M30 126H210','line',5);path('M30 126H110','teal',5);circle(110,126,5,'cream');text(120,148,'A → B / STATIC POSITION','dim','middle')
   else:text(120,136,c['state'] if c['state']!='STATIC' else 'ACKNOWLEDGED STATE','accent','middle');text(120,154,'NO LIVE TRANSPORT','dim','middle')
  else:
   for rad in [19,40]:circle(120,116,rad,'roast','line')
   pts=[(55,83),(185,83),(55,149),(185,149)]
   for i,(x,y) in enumerate(pts):
    nx,ny=pts[(i+1)%4];path(f'M{x} {y}L{nx} {ny}','teal' if i<2 else 'line');circle(x,y,20,'lab','teal' if i<2 else 'line');text(x,y+4,'G'+str(i+1),anchor='middle')
   for i in range(13):circle(120+math.cos(i*2.4)*12,116+math.sin(i*2.4)*10,1.2,'caramel','caramel')
   text(120,176,'STATIC ROUTING / NOT ACTIVITY','dim','middle')
 elif c['group']=='fx':
  # Effect-specific schematic shapes, no measured signal or bypass control.
  title=c['title']
  for y in [78,101,124]:path(f'M15 {y}H225','line',.5)
  if title.startswith('SLICER'):
   for i in range(16):rect(16+i*13,82,9,38,'teal' if i%4<2 else 'well','line',1)
  elif 'DLY' in title:
   for i in range(6):rect(20+i*34,120-(45-i*6),12,45-i*6,'caramel',rx=2)
  elif 'REVERB' in title:
   for i in range(36):path(f'M{18+i*5.7} {101-math.exp(-i/13)*25*(i%3+1)/3}v{math.exp(-i/13)*50*(i%3+1)/3}','teal')
  elif 'CHOR' in title or 'PHASR' in title or 'FLANG' in title:
   for phase,col in [(0,'teal'),(1.3,'caramel')]:path('M'+'L'.join(f'{16+i*2.1:.1f} {101+math.sin(i/12+phase)*21:.1f}' for i in range(100)),col,1.5)
  else:
   path('M16 112L36 112L54 80L88 80L112 122L150 122L172 83L205 83L225 111','caramel',2)
  text(120,146,'ILLUSTRATIVE / NOT AUDIO','dim','middle');text(120,165,'SHARED BUS' if title.startswith(('DLY','REVERB','CHORUS')) else 'TRACK-LOCAL PROCESSING','accent','middle')
 elif c.get('rows'):
  if c['id'].startswith('menu-'):
   text(12,205,'ALGORITHM TAB / PRESETS ROW','dim');text(12,224,'OCT− / OCT+ VALUE OR ACTION','dim')
  rows=c['rows']
  if len(rows)>3:
   for i,row in enumerate(rows):text(14,72+i*14,row[0],'accent' if i==0 else 'dim')
  else:
   selected=int(c['id'][-1])-1 if '-row' in c['id'] else 0
   for j,row in enumerate(rows):
    for i,name in enumerate(row):
     x=8+i*57;y=65+j*34;rect(x,y,54,30,'lab' if j==selected else 'well','teal' if j==selected else 'line',2);text(x+27,y+19,name,anchor='middle')
   text(120,178,'SELECT ROW / K1–K4 COLUMNS','dim','middle')
 elif c['id'].startswith('personality-'):
  key=c['id'].split('-')[1];col={'cloud':'cloud','frozen':'frozen','stutter':'stutter','shimmer':'shimmer'}[key]
  for i in range(27):
   x=19+(i*37)%201;y=77+(i*17)%65
   if key=='frozen':path(f'M{x-3} {y}l3 -4l3 4l-3 4Z',col)
   elif key=='stutter':rect(x,y,5,12,col)
   elif key=='shimmer':path(f'M{x-3} {y}h6M{x} {y-3}v6',col)
   else:circle(x,y,2,'well',col)
  text(120,168,'ILLUSTRATIVE GRAIN FIELD','dim','middle')
 elif c['title']=='MIXER':
  for i in range(4):
   x=22+i*55;rect(x,72,30,87,'well','line',2);path(f'M{x+15} 79V150','line',3);rect(x+5,91+i*11,20,6,'cream');text(x+15,174,'CH'+str(i+1),anchor='middle')
 elif c['title'] in ['STEP','DETAIL','AUTOMATION']:
  for i in range(16):rect(12+i*14,81,10,31,'teal' if i in [0,4,7,10] else 'well','line');text(14,142,'STATIC STEP / EVENT SELECTION','dim');text(14,165,'KEYS: WRITE / PRESETS: CURSOR','dim')
 elif c['title']=='MOD':
  for i,(src,dst,amt) in enumerate([('LFO','CUTOFF','+12'),('ENV','SPREAD','+8'),('VEL','TONE','+10'),('OFF','OFF','0')]):text(12,76+i*26,str(i+1),'dim');text(35,76+i*26,src);text(92,76+i*26,'→ '+dst);text(225,76+i*26,amt,'accent','end')
 else:
  # Context-specific list treatment, no fictitious live values.
  labels={'USER':['USER SLOT 01','LOAD / ERASE / SAVE','32 SLOTS • SOURCE CAPACITY'],'PRESETS':['GRAIN / FACTORY','BROWSER SELECTION','NATIVE REFERENCE BANK'],'PHRASES':['PHRASE SELECTION','OCT+ LOAD','PRESERVE TRACK OWNERSHIP'],'PROJECT':['PROJECT SLOT 1','OCT+ CONFIRM ACTION','EDIT NAME'],'TOOLS':['CLEAR SEQUENCE','INIT / CLEAN INIT','OCT+ EXECUTE'],'CLOCK':['BPM 120','SWING 0','CLOCK INT'],'SONG':['01  A  A  —  —','REPEATS 1','STOP TO EDIT'],'SAMPLE SOURCE':['SRC SELECTOR','RAW ID / SOURCE ZONE','NOT WEB SAMPLE UPLOAD']}.get(c['title'],['SOURCE-DEFINED CONTROLS','STATIC REFERENCE VALUES','NOT CONNECTED TO HARDWARE'])
  for i,s in enumerate(labels):rect(10,69+i*31,220,27,'panel','line',2);text(18,87+i*31,s,'accent' if i==0 else 'dim')
 # Four encoder assignments, exact left-to-right columns, two lines where necessary.
 controls=c['controls'];rect(0,191,240,35,'lab')
 if c['id'].startswith('menu-'):text(12,205,'ALGORITHM TAB / PRESETS ROW','dim');text(12,223,'OCT− / OCT+ VALUE OR ACTION','dim')
 for i,label in enumerate(controls):
  x=30+i*60;text(x,204,'K'+str(i+1),'dim','middle')
  if len(label)>9:
   words=label.replace('/',' / ').split();half=max(1,len(words)//2);a=' '.join(words[:half]);b=' '.join(words[half:]);a,b=(label[:6],label[6:]) if len(words)==1 else (a,b);text(x,216,a,anchor='middle');text(x,228,b,anchor='middle')
  else:text(x,220,label,anchor='middle')
 parts.append('</svg>');return ''.join(parts)
for c in d['concepts']:(out/(c['id']+'.svg')).write_text(render(c))
# Browseable gallery with a one-screen export route.
page='''<!doctype html><meta charset="utf-8"><title>Complete native laboratory concepts</title><link rel="stylesheet" href="laboratory-tokens.css"><style>body{background:var(--lab-roast);color:var(--lab-cream);font:14px InterTight,sans-serif;margin:24px}a{color:var(--lab-teal)}.gallery{display:grid;grid-template-columns:repeat(auto-fill,260px);gap:20px}figure{margin:0}img{width:240px;height:240px}figcaption{font-size:12px;max-width:240px;min-height:80px}h1{font-size:24px}body.export{margin:0;width:240px;height:240px}body.export>*{display:none}body.export #export{display:block;width:240px;height:240px}</style><h1>Native laboratory / source-grounded visual proposals</h1><p>Static concepts only. No firmware rendering or live activity. CH1 is illustrative; accents follow selected personality. Original 240×240 schematic source included.</p><p><a href="review.html">Review index</a> · <a href="review-data/report.md">Source coverage and restrictions</a></p><div class="gallery" id="gallery"></div><img id="export" hidden><script>fetch('review-data/native-page-inventory.json').then(r=>r.json()).then(d=>{let id=new URLSearchParams(location.search).get('screen');if(id){let c=d.concepts.find(x=>x.id===id);if(!c)throw Error('Unknown concept');document.body.className='export';let e=document.querySelector('#export');e.hidden=false;e.remove();fetch('concepts/'+id+'.svg').then(r=>r.text()).then(s=>{let v=new DOMParser().parseFromString(s.replaceAll('../fonts/','fonts/'),'image/svg+xml').documentElement;v.id='export';document.body.append(v)});return}for(let c of d.concepts){let f=document.createElement('figure'),i=document.createElement('img'),t=document.createElement('figcaption');i.src='review-assets/native-'+c.id+'.png';i.alt=c.title+' / '+c.state;t.textContent=c.title+' — '+c.state+' · '+c.note;f.append(i,t);document.querySelector('#gallery').append(f)}})</script>'''
(r/'site/native-complete.html').write_text(page)
(r/'site/review-data').mkdir(exist_ok=True)
(r/'site/review-data/native-page-inventory.json').write_text(json.dumps(d,indent=2)+'\n')
print('Generated',len(d['concepts']),'original SVG concepts')
