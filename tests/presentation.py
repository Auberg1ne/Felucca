#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,argparse,asyncio,json,threading,functools,os
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from playwright.async_api import async_playwright
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();out=a.out.resolve();out.mkdir(exist_ok=False,parents=True);root=pathlib.Path(__file__).resolve().parents[1]
class Quiet(SimpleHTTPRequestHandler):
 def log_message(self,*a):pass
s=ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Quiet,directory=str(root)));threading.Thread(target=s.serve_forever,daemon=True).start();origin=f'http://127.0.0.1:{s.server_port}'
async def main():
 async with async_playwright() as pw:
  b=await pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,chromium_sandbox=False,env={**os.environ,'HOME':str(out/'browser-home'),'XDG_CONFIG_HOME':str(out/'browser-home/config'),'XDG_CACHE_HOME':str(out/'browser-home/cache')});c=await b.new_context(color_scheme='dark',viewport={'width':1440,'height':900});page=await c.new_page();errors=[];page.on('pageerror',lambda e:errors.append(str(e)));await page.add_init_script("window.__midiRequests=0;navigator.requestMIDIAccess=()=>{window.__midiRequests++;return Promise.reject(Error('No hardware attached in qualification'))}")
  await page.goto(origin+'/site/editor.html?mock=1');await page.locator('#connect').click();await page.wait_for_function("document.querySelector('#groups').children.length>0 && !document.querySelector('#connect').disabled");await page.evaluate('document.fonts.ready')
  assert await page.evaluate("getComputedStyle(document.body).backgroundColor")=='rgb(33, 28, 24)'
  sizes={}
  for w,h in [(1440,900),(1920,1080),(375,900)]:
   await page.set_viewport_size({'width':w,'height':h});await page.wait_for_timeout(100);sizes[str(w)]=await page.evaluate('({width:innerWidth,scrollWidth:document.documentElement.scrollWidth,height:document.documentElement.scrollHeight})');assert sizes[str(w)]['width']==sizes[str(w)]['scrollWidth'];await page.screenshot(path=str(out/f'after-sound-{w}x{h}.png'),full_page=True)
  await page.goto(origin+'/site/editor.html?mock=1&profile=historical');await page.locator('#connect').click();await page.wait_for_function("document.querySelector('#groups').children.length>0 && !document.querySelector('#connect').disabled");assert 'HISTORICAL MOCK' in await page.locator('#lab-mode').inner_text();assert await page.evaluate('__midiRequests')==0
  await page.goto(origin+'/site/editor.html');assert 'HARDWARE · NOT CONNECTED' in await page.locator('#lab-mode').inner_text();await page.locator('#connect').click();await page.wait_for_function('__midiRequests===1');assert 'NOT CONNECTED' in await page.locator('#lab-mode').inner_text()
  await page.goto(origin+'/site/editor.html?simulator=invalid');await page.wait_for_function("!document.querySelector('#connect').disabled");assert 'SIMULATOR · NOT READY' in await page.locator('#lab-mode').inner_text();assert 'read-only' in (await page.locator('#status').inner_text()).lower() or 'simulator' in (await page.locator('#status').inner_text()).lower()
  for name in ['HOME','GRAIN','ENV','MOD','MIXER']:
   await page.goto(origin+'/site/lab-native-concepts.html?screen='+name);await page.evaluate('document.fonts.ready');q=page.locator('[data-page='+name+']');assert await q.bounding_box()=={'x':0,'y':0,'width':240,'height':240};await q.screenshot(path=str(out/('native-concept-'+name.lower()+'.png')));assert Image.open(out/('native-concept-'+name.lower()+'.png')).size==(240,240)
  assert not errors,errors;await b.close();result={'result':'PASS','dark_OS_palette':'roast, not black','sizes':sizes,'historical_mock_label':'PASS','hardware_no_false_connection':'PASS','invalid_readonly_bridge_no_false_ready':'PASS','native_concepts':5,'native_dimensions':[240,240],'page_errors':errors,'hardware_tested':False,'browser_sandbox':False};(out/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
try:asyncio.run(main())
finally:s.shutdown();s.server_close()
