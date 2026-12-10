#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused actual UI input semantics, index routes, and source-only launcher checks."""
import argparse,pathlib,json,threading,functools,asyncio,subprocess,tarfile,io,tempfile,os
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from playwright.async_api import async_playwright
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False);r=pathlib.Path(__file__).resolve().parents[1]
class Quiet(SimpleHTTPRequestHandler):
 def log_message(self,*a):pass
old=pathlib.Path(tempfile.mkdtemp(prefix='approved-controls-'))
with tarfile.open(fileobj=io.BytesIO(subprocess.check_output(['git','archive','c466a8e17759e86b519c3c3949c249cdd7738637','site'],cwd=r))) as t:t.extractall(old,filter='data')
servers=[]
for base in [old/'site',r/'site']:
 s=ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Quiet,directory=str(base)));threading.Thread(target=s.serve_forever,daemon=True).start();servers.append(s)
async def main():
 async with async_playwright() as pw:
  b=await pw.chromium.launch(executable_path='/usr/bin/chromium',headless=True,chromium_sandbox=False,env={**os.environ,'HOME':str(a.out/'browser-home')});records=[]
  for i,s in enumerate(servers):
   ctx=await b.new_context(viewport={'width':1440,'height':900});page=await ctx.new_page();await page.goto(f'http://127.0.0.1:{s.server_port}/editor.html?mock=1');await page.locator('#connect').click();await page.wait_for_function("document.querySelector('#groups').children.length>0&&!document.querySelector('#connect').disabled");grain=page.locator('.group').filter(has=page.get_by_role('heading',name='PERSONALITY / D',exact=True));q=grain.get_by_title('C',exact=True);await q.fill('20');await q.dispatch_event('input');await q.dispatch_event('change');await page.wait_for_timeout(450);values=[await q.input_value()]
   await q.focus();await page.keyboard.press('Shift+ArrowRight');await page.wait_for_timeout(450);values.append(await q.input_value());await q.dispatch_event('wheel',{'deltaY':-50,'deltaX':0,'deltaMode':0});await page.wait_for_timeout(450);values.append(await q.input_value());await q.dispatch_event('dblclick');await page.wait_for_timeout(450);values.append(await q.input_value());assert values==['20','30','31','0'],values
   assert await q.evaluate('(e)=>document.activeElement===e');style=await q.evaluate('(e)=>({outline:getComputedStyle(e).outlineStyle,width:getComputedStyle(e).outlineWidth})');assert style['outline']!='none' and style['width']!='0px',style
   await page.locator('#tabs [data-tab=sound]').focus();await page.keyboard.press('ArrowRight');assert await page.evaluate("document.activeElement.dataset.tab==='fm6'");records.append(values)
   if i:
    errs=[];page.on('pageerror',lambda e:errs.append(str(e)));origin=f'http://127.0.0.1:{s.server_port}'
    await page.goto(origin+'/review.html');await page.wait_for_function("document.querySelectorAll('#native img').length>0");assert await page.locator('#web img').count()==8
    await page.get_by_role('button',name='All',exact=True).click();assert await page.locator('#native article').count()==128
    bad=[]
    for link in ['review-data/native-page-inventory.json','review-data/report.md','review-data/coverage.md','review-assets/web-contact-sheet.jpg','review-assets/fx-contact-sheet.jpg','review-assets/storm-contact-sheet.jpg','review-assets/native-contact-sheet.jpg','native-complete.html?screen=storm-main','home-laboratory-storyboard.html','storm-laboratory-reference.html']:
     res=await page.request.get(origin+'/'+link)
     if res.status!=200:bad.append([link,res.status])
    assert not bad,bad
    await page.goto(origin+'/native-complete.html?screen=storm-main');await page.wait_for_selector('svg#export');await page.evaluate('document.fonts.ready');await page.locator('svg#export').screenshot(path=str(a.out/'launcher-native-check.png'))
    assert not errs,errs
   await ctx.close()
  await b.close();result={'result':'PASS','baseline_and_candidate_values':records,'wheel_shift_reset':'exact [20,30,31,0] on both','focus_visible':'PASS','tab_arrow_navigation':'PASS','site_only_launcher_routes':'PASS','review_native_entries':128,'hardware_tested':False};(a.out/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
try:asyncio.run(main())
finally:
 for s in servers:s.shutdown();s.server_close()
