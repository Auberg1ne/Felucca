#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fast deterministic 240×240 concept rasterization and bounds checks; no firmware."""
import argparse,pathlib,json,asyncio,threading,functools,os
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from playwright.async_api import async_playwright
from PIL import Image,ImageDraw,ImageFont
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False);r=pathlib.Path(__file__).resolve().parents[1];inv=json.loads((r/'design/native-page-inventory.json').read_text())
class Quiet(SimpleHTTPRequestHandler):
 def log_message(self,*a):pass
s=ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Quiet,directory=str(r/'site')));threading.Thread(target=s.serve_forever,daemon=True).start();origin=f'http://127.0.0.1:{s.server_port}'
def sheet(group,name,cols):
 cs=[c for c in inv['concepts'] if group=='all' or c['group']==group];w=260;h=280;im=Image.new('RGB',(w*cols,((len(cs)+cols-1)//cols)*h),'#211C18');d=ImageDraw.Draw(im);font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',12)
 for i,c in enumerate(cs):
  x=i%cols*w;y=i//cols*h;im.paste(Image.open(out/('native-'+c['id']+'.png')).convert('RGB'),(x+10,y+25));d.text((x+10,y+5),c['id'][:34],font=font,fill='#E4D4B5')
 im.save(out/name,quality=88)
async def main():
 async with async_playwright() as pw:
  b=await pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,chromium_sandbox=False,env={**os.environ,'HOME':str(out/'browser-home')});page=await b.new_page(viewport={'width':240,'height':240});errors=[];page.on('pageerror',lambda e:errors.append(str(e)));await page.goto(origin+'/native-complete.html?screen=env');await page.wait_for_selector('svg#export');await page.evaluate('document.fonts.ready');records=[]
  for c in inv['concepts']:
   await page.evaluate("async id=>{let s=await(await fetch('concepts/'+id+'.svg')).text();let v=new DOMParser().parseFromString(s.replaceAll('../fonts/','fonts/'),'image/svg+xml').documentElement;v.id='export';document.querySelector('svg#export').replaceWith(v)}",c['id']);await page.evaluate('document.fonts.ready')
   svg=page.locator('svg#export');bounds=await svg.bounding_box();assert bounds=={'x':0,'y':0,'width':240,'height':240},bounds
   outside=await svg.evaluate("e=>[...e.querySelectorAll('text')].filter(t=>{let b=t.getBBox();return b.x<-.5||b.x+b.width>240.5||b.y<0||b.y+b.height>240.5}).map(t=>t.textContent)");assert not outside,(c['id'],outside)
   minimum=await svg.evaluate("e=>Math.min(...[...e.querySelectorAll('text')].map(t=>parseFloat(getComputedStyle(t).fontSize)))");assert minimum>=11,(c['id'],minimum)
   file='native-'+c['id']+'.png';await svg.screenshot(path=str(out/file));assert Image.open(out/file).size==(240,240);records.append({'id':c['id'],'bounds':bounds,'min_font_px':minimum,'outside':outside})
  assert not errors,errors;await b.close()
 result={'result':'PASS','kind':'browser-rasterized static source SVG, not firmware','native':len(records),'dimensions':[240,240],'minimum_label_px':11,'records':records,'page_errors':errors,'hardware_tested':False};(out/'results.json').write_text(json.dumps(result,indent=2)+'\n')
 for args in [('all','native-contact-sheet.jpg',5),('fx','fx-contact-sheet.jpg',4),('storm','storm-contact-sheet.jpg',4)]:sheet(*args)
 print(json.dumps({k:v for k,v in result.items() if k!='records'},indent=2))
try:asyncio.run(main())
finally:s.shutdown();s.server_close()
