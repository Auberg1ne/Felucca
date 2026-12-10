#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Actual before/after editor tests. No hardware; optional Playwright/Pillow dependencies."""
import argparse,pathlib,tempfile,subprocess,tarfile,io,threading,functools,json,asyncio,os
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from playwright.async_api import async_playwright
from PIL import Image,ImageDraw,ImageFont
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False);r=pathlib.Path(__file__).resolve().parents[1];old=pathlib.Path(tempfile.mkdtemp(prefix='lab-baseline-'))
data=subprocess.check_output(['git','archive','1f13685181957aa1cbda66aa0ee9fa9d05edd7b9','site'],cwd=r)
with tarfile.open(fileobj=io.BytesIO(data)) as t:t.extractall(old,filter='data')
class Quiet(SimpleHTTPRequestHandler):
 def log_message(self,*a):pass
servers=[]
for base in [old,r]:
 s=ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Quiet,directory=str(base)));threading.Thread(target=s.serve_forever,daemon=True).start();servers.append(s)
async def main():
 async with async_playwright() as pw:
  b=await pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,chromium_sandbox=False,env={**os.environ,'HOME':str(out/'browser-home'),'XDG_CONFIG_HOME':str(out/'browser-home/config'),'XDG_CACHE_HOME':str(out/'browser-home/cache')})
  records={};errors=[];shots=[]
  for n,edition in enumerate(['before','after']):
   ctx=await b.new_context(viewport={'width':1440,'height':900},color_scheme='light');page=await ctx.new_page();page.on('pageerror',lambda e:errors.append(str(e)));origin=f'http://127.0.0.1:{servers[n].server_port}'
   await page.route('**/*',lambda route:route.continue_() if route.request.url.startswith(origin) else route.abort())
   await page.add_init_script("window.__midiRequests=0;navigator.requestMIDIAccess=()=>{window.__midiRequests++;return Promise.reject(Error('No hardware in visual qualification'))}")
   await page.goto(origin+'/site/editor.html?mock=1');await page.locator('#connect').click();await page.wait_for_function("document.querySelector('#groups').children.length>0 && !document.querySelector('#connect').disabled")
   await page.evaluate('document.fonts.ready');await page.wait_for_timeout(100)
   rec={'types':[],'sizes':{},'tabs':await page.locator('#tabs button').evaluate_all('(es)=>es.map(e=>e.dataset.tab)')}
   for w,h in [(1440,900),(1920,1080)]:
    await page.set_viewport_size({'width':w,'height':h});await page.wait_for_timeout(100);f=f'{edition}-sound-{w}x{h}.png';await page.screenshot(path=str(out/f),full_page=True);shots.append(f)
    rec['sizes'][str(w)]=await page.evaluate('({width:innerWidth,scrollWidth:document.documentElement.scrollWidth,height:document.documentElement.scrollHeight})')
   grain=page.locator('.group').filter(has=page.get_by_role('heading',name='PERSONALITY / D',exact=True));await page.set_viewport_size({'width':1440,'height':900})
   for i,name in enumerate(['cloud','frozen','stutter','shimmer']):
    await grain.get_by_title('TYPE',exact=True).select_option(str(i));await page.wait_for_timeout(400)
    assert await grain.get_by_title('TYPE',exact=True).input_value()==str(i)
    controls=await page.locator('#groups input,#groups select,#seqgroups input,#seqgroups select,#setgroups input,#setgroups select').evaluate_all("es=>es.map(e=>[e.tagName,e.title,e.type,e.min||'',e.max||'',e.step||'',e.tagName==='SELECT'?[...e.options].map(x=>x.value):null]).sort((a,b)=>JSON.stringify(a).localeCompare(JSON.stringify(b)))")
    assert ['SPREAD','DRIFT','CHAOS','SPARKLE'][i] in await grain.inner_text();rec['types'].append(controls)
    if n:assert await page.locator('body').get_attribute('data-personality')==str(i)
    f=f'{edition}-{name}.png';await grain.screenshot(path=str(out/f));shots.append(f)
   c=grain.get_by_title('C',exact=True);await c.fill('55');await c.dispatch_event('input');await page.wait_for_timeout(650)
   for k in [1,2,3,0]:
    await page.locator('#trackbtns button').nth(k).click();await page.wait_for_function("k=>document.querySelectorAll('#trackbtns button')[k].getAttribute('aria-pressed')==='true'",arg=k);await page.wait_for_timeout(900)
   assert await grain.get_by_title('C',exact=True).input_value()=='55'
   # Actual legacy UI preset changes, with the existing explicit D/WIN safeguards respected.
   for pi in [4,8,12,16]:
    for title,val in [('C','0'),('WIN','64')]:
     q=grain.get_by_title(title,exact=True);await q.fill(val);await q.dispatch_event('input');await q.dispatch_event('change');await page.wait_for_timeout(450)
    await page.locator('#preset').select_option(str(pi));await page.wait_for_timeout(1100)
    expected=await page.evaluate('i=>MOD119_PROFILE.presets[i].p[118]',pi);assert await grain.get_by_title('C',exact=True).input_value()==str(expected),(edition,pi)
   for tab in ['sequencer','tracks','library','samples','projects','settings','fm6','sound']:
    await page.locator(f'#tabs [data-tab={tab}]').click();await page.wait_for_timeout(120)
    if tab in ['sequencer','tracks']:f=f'{edition}-{tab}.png';await page.screenshot(path=str(out/f),full_page=True);shots.append(f)
   if n:
    assert not await page.locator('a[href*="installer"]').count();assert 'OFFLINE MOD119' in await page.locator('#lab-mode').inner_text();assert 'Polling' not in await page.locator('#live').inner_text();assert 'RAM-only' in await page.locator('#mock').inner_text()
    for w in [375,768]:
     await page.set_viewport_size({'width':w,'height':900});dims=await page.evaluate('({w:innerWidth,s:document.documentElement.scrollWidth})');assert dims['s']<=dims['w'],dims
     f=f'after-responsive-{w}.png';await page.screenshot(path=str(out/f),full_page=True);shots.append(f)
    native=await ctx.new_page();await native.goto(origin+'/site/lab-native-concepts.html');await native.evaluate('document.fonts.ready')
    for name in ['HOME','GRAIN','ENV','MOD','MIXER']:
     await native.goto(origin+'/site/lab-native-concepts.html?screen='+name);await native.evaluate('document.fonts.ready')
     q=native.locator(f'[data-page={name}]');assert await q.evaluate('(e)=>e.clientWidth===238 && e.clientHeight===238');f='native-concept-'+name.lower()+'.png';await q.screenshot(path=str(out/f));shots.append(f);assert Image.open(out/f).size==(240,240)
   assert await page.evaluate('__midiRequests')==0;records[edition]=rec;await ctx.close()
  assert records['before']['types']==records['after']['types'],'control descriptors/limits changed';assert records['before']['tabs']==records['after']['tabs'];assert not errors,errors
  await b.close()
  compact={'result':'PASS','baseline':'1f13685181957aa1cbda66aa0ee9fa9d05edd7b9','control_sets_and_ranges':'exact before/after match across all4 personalities','controls_per_personality':[len(x) for x in records['after']['types']],'tab_ids':'unchanged; all8 exercised','four_channel_edit_retention':'PASS','four_actual_factory_UI_loads':'PASS','mode_wording':'offline correctly identified; no polling claim','native_images':'5 static240x240 concepts, NOT firmware screenshots','browser_sandbox':False,'hardware_tested':False,'page_errors':errors,'sizes':{k:v['sizes'] for k,v in records.items()},'screenshots':shots}
  (out/'results.json').write_text(json.dumps(compact,indent=2)+'\n');print(json.dumps(compact,indent=2))
  pics=[x for x in shots if x.startswith(('before-sound','after-sound')) or x.startswith('native-concept')];sheet=Image.new('RGB',(1200,((len(pics)+2)//3)*350),'#211C18');d=ImageDraw.Draw(sheet);font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',14)
  for i,name in enumerate(pics):
   im=Image.open(out/name).convert('RGB');im.thumbnail((384,310));x=i%3*400;y=i//3*350;sheet.paste(im,(x+(400-im.width)//2,y));d.text((x+8,y+320),name,font=font,fill='#E4D4B5')
  sheet.save(out/'visual-contact-sheet.jpg',quality=90)
try:asyncio.run(main())
finally:
 for s in servers:s.shutdown();s.server_close()
