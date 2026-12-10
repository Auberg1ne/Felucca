#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Presentation qualification and actual Chromium captures. No hardware/network writes.
Python Playwright + Pillow; system Chromium. Output directory must not exist.
"""
import argparse,pathlib,json,asyncio,threading,functools,os,subprocess,tarfile,io,tempfile
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from playwright.async_api import async_playwright
from PIL import Image,ImageDraw,ImageFont
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--web-only',action='store_true');a=p.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False);r=pathlib.Path(__file__).resolve().parents[1]
class Quiet(SimpleHTTPRequestHandler):
 def log_message(self,*a):pass
old=pathlib.Path(tempfile.mkdtemp(prefix='lab-approved-parent-'))
with tarfile.open(fileobj=io.BytesIO(subprocess.check_output(['git','archive','c466a8e17759e86b519c3c3949c249cdd7738637','site'],cwd=r))) as t:t.extractall(old,filter='data')
servers=[]
for base in [r,old]:
 s=ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Quiet,directory=str(base)));threading.Thread(target=s.serve_forever,daemon=True).start();servers.append(s)
origin=f'http://127.0.0.1:{servers[0].server_port}';inv=json.loads((r/'design/native-page-inventory.json').read_text());errors=[];results={'parent':'c466a8e17759e86b519c3c3949c249cdd7738637','hardware_tested':False,'native':'static SVG proposals, not firmware','scroll':{},'dialogs':[],'native_bounds':[]};shots=[]
def sheet(names,target,cols=4,width=300,height=270):
 image=Image.new('RGB',(cols*width,((len(names)+cols-1)//cols)*height),'#211C18');draw=ImageDraw.Draw(image);font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',12)
 for i,f in enumerate(names):
  im=Image.open(out/f).convert('RGB');im.thumbnail((width-12,height-35));x=(i%cols)*width;y=(i//cols)*height;image.paste(im,(x+6,y+25));draw.text((x+6,y+5),pathlib.Path(f).stem[:42],font=font,fill='#E4D4B5')
 image.save(out/target,quality=88)
async def main():
 async with async_playwright() as pw:
  b=await pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,chromium_sandbox=False,env={**os.environ,'HOME':str(out/'browser-home'),'XDG_CONFIG_HOME':str(out/'browser-home/config'),'XDG_CACHE_HOME':str(out/'browser-home/cache')})
  ctx=await b.new_context(viewport={'width':1440,'height':900});page=await ctx.new_page();page.on('pageerror',lambda e:errors.append(str(e)))
  await page.route('**/*',lambda route:route.continue_() if route.request.url.startswith(origin) else route.abort())
  await page.add_init_script("window.__midiRequests=0;navigator.requestMIDIAccess=()=>{window.__midiRequests++;return Promise.reject(Error('No hardware during review qualification'))}")
  await page.goto(origin+'/site/editor.html?mock=1');await page.evaluate('document.fonts.ready');await page.screenshot(path=str(out/'landing.png'),full_page=True);shots.append('landing.png')
  await page.locator('#connect').click();await page.wait_for_function("document.querySelector('#groups').children.length>0&&!document.querySelector('#connect').disabled")
  await page.evaluate('document.fonts.ready')
  tabs=await page.locator('#tabs button').evaluate_all('(es)=>es.map(e=>e.dataset.tab)');assert len(tabs)==8
  for w,h in [(1440,900),(1920,1080),(768,900),(375,900)]:
   await page.set_viewport_size({'width':w,'height':h})
   for tab in tabs:
    await page.locator(f'#tabs [data-tab={tab}]').click();await page.wait_for_timeout(80)
    dims=await page.evaluate('({width:innerWidth,scrollWidth:document.documentElement.scrollWidth,height:document.documentElement.scrollHeight,viewport:innerHeight})');assert dims['scrollWidth']==w,(tab,dims);results['scroll'][f'{w}/{tab}']=dims
    f=f'web-{tab}-{w}.png';await page.screenshot(path=str(out/f),full_page=True);shots.append(f)
  await page.set_viewport_size({'width':1440,'height':900});await page.locator('#tabs [data-tab=sound]').click()
  grain=page.locator('.group').filter(has=page.get_by_role('heading',name='PERSONALITY / D',exact=True))
  for i,name in enumerate(['cloud','frozen','stutter','shimmer']):
   await grain.get_by_title('TYPE',exact=True).select_option(str(i));await page.wait_for_timeout(350);assert await page.locator('body').get_attribute('data-personality')==str(i)
   f=f'web-personality-{name}.png';await page.screenshot(path=str(out/f),full_page=True);shots.append(f)
  # Existing range input keyboard semantics; wheel/Shift/reset tested against exact parent separately.
  control=grain.get_by_title('C',exact=True);await control.focus();await page.keyboard.press('ArrowRight');assert await control.evaluate('(e)=>document.activeElement===e')
  dialog_messages=[]
  async def cancel(d):dialog_messages.append({'type':d.type,'message':d.message});await d.dismiss()
  page.on('dialog',cancel);await page.locator('#init').click();await page.wait_for_timeout(150);assert dialog_messages;results['dialogs']=dialog_messages
  # Actual local library IndexedDB import from existing button, no device writes.
  for title,val in [('C','0'),('WIN','64')]:
   q=grain.get_by_title(title,exact=True);await q.fill(val);await q.dispatch_event('input');await q.dispatch_event('change');await page.wait_for_timeout(500)
  await page.locator('#preset').select_option('0');await page.wait_for_timeout(700)
  await page.locator('#factlib').click();await page.wait_for_timeout(1000)
  await page.locator('#tabs [data-tab=library]').click();await page.wait_for_timeout(200)
  results['local_library_count']=await page.locator('#libcount').inner_text();assert results['local_library_count']!='0 / 0',results['local_library_count'];await page.screenshot(path=str(out/'web-library-populated.png'),full_page=True);shots.append('web-library-populated.png')
  # Dynamic graphics do not trigger MIDI access in offline mode.
  assert await page.evaluate('__midiRequests')==0
  # Capability states: real denied MIDI connection; invalid simulator remains read-only/not-ready.
  for url,name in [('/site/editor.html','hardware-disconnected'),('/site/editor.html?simulator=invalid','simulator-unavailable'),('/site/editor.html?mock=1&profile=historical','historical')]:
   await page.goto(origin+url);await page.wait_for_timeout(100)
   if name=='historical':await page.locator('#connect').click();await page.wait_for_function("!document.querySelector('#connect').disabled")
   if name=='hardware-disconnected':await page.locator('#connect').click();await page.wait_for_timeout(150)
   await page.screenshot(path=str(out/(name+'.png')),full_page=True);shots.append(name+'.png')
  # Source-derived concepts use inline SVG and the same Inter Tight font; no bitmap artwork.
  for c in ([] if a.web_only else inv['concepts']):
   await page.goto(origin+'/site/native-complete.html?screen='+c['id']);await page.wait_for_selector('svg#export');await page.evaluate('document.fonts.ready')
   bounds=await page.locator('svg#export').evaluate('e=>[e.getBoundingClientRect().width,e.getBoundingClientRect().height]');assert bounds==[240,240]
   bad=await page.locator('svg#export').evaluate("e=>[...e.querySelectorAll('text')].map(t=>({text:t.textContent,b:t.getBBox()})).filter(x=>x.b.x<-.5||x.b.x+x.b.width>240.5||x.b.y<0||x.b.y+x.b.height>240.5).map(x=>x.text)")
   results['native_bounds'].append({'id':c['id'],'outside':bad})
   f='native-'+c['id']+'.png';await page.locator('svg#export').screenshot(path=str(out/f));assert Image.open(out/f).size==(240,240);shots.append(f)
  for url,name in [('storm-laboratory-reference.html','storm-web-reference'),('home-laboratory-storyboard.html','home-storyboard')]:
   await page.goto(origin+'/site/'+url);await page.set_viewport_size({'width':1440,'height':900});await page.evaluate('document.fonts.ready');await page.screenshot(path=str(out/(name+'.png')),full_page=True);shots.append(name+'.png')
  # Exact approved-parent comparison, same conditions, not the older V1.5a design.
  parent=await ctx.new_page();await parent.goto(f'http://127.0.0.1:{servers[1].server_port}/site/editor.html?mock=1');await parent.locator('#connect').click();await parent.wait_for_function("document.querySelector('#groups').children.length>0&&!document.querySelector('#connect').disabled");await parent.evaluate('document.fonts.ready');await parent.screenshot(path=str(out/'approved-parent-sound.png'),full_page=True);shots.append('approved-parent-sound.png')
  await b.close()
 assert not errors,errors
 outside=[x for x in results['native_bounds'] if x['outside']];results['native_outside']=outside;results['page_errors']=errors;results['screenshots']=shots;results['result']='PASS' if not outside else 'BOUNDS REVIEW REQUIRED'
 (out/'results.json').write_text(json.dumps(results,indent=2)+'\n')
 native=['native-'+c['id']+'.png' for c in ([] if a.web_only else inv['concepts'])];
 if native:sheet(native,'native-contact-sheet.jpg',5,260,280)
 for group in ([] if a.web_only else ['fx','storm']):sheet(['native-'+c['id']+'.png' for c in inv['concepts'] if c['group']==group],group+'-contact-sheet.jpg',4,260,280)
 sheet(['approved-parent-sound.png','web-sound-1440.png','web-personality-cloud.png','web-personality-frozen.png','web-personality-stutter.png','web-personality-shimmer.png'],'web-contact-sheet.jpg',3,420,420)
 print(json.dumps({'result':results['result'],'screenshots':len(shots),'native':len(native),'bounds_issues':outside,'dialogs':dialog_messages},indent=2))
try:asyncio.run(main())
finally:
 for s in servers:s.shutdown();s.server_close()
