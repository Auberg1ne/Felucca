// SPDX-License-Identifier: GPL-3.0-only
import fs from 'node:fs';import path from 'node:path';import assert from 'node:assert/strict';import {createRequire} from 'node:module';
const require=createRequire(import.meta.url),{chromium}=require('playwright');
const [root,desc,out]=process.argv.slice(2);fs.mkdirSync(out,{recursive:true});
const html=fs.readFileSync(path.join(root,'web/editor.html'),'utf8'),proto=html.slice(html.indexOf('/*PROTO-BEGIN*/'),html.indexOf('/*PROTO-END*/'));
const tables=JSON.parse(fs.readFileSync(desc,'utf8')),fixture=fs.readFileSync(path.join(root,'tools/u41/browser_fixture.js'),'utf8');
const browser=await chromium.launch({executablePath:'/usr/bin/chromium',headless:true,args:['--no-sandbox']});let checks=0;const results=[],screens=[];
const context=await browser.newContext({viewport:{width:1440,height:900}});await context.addInitScript({content:'('+fixture+')('+JSON.stringify({proto,tables})+')'});
const page=await context.newPage();const errors=[];page.on('pageerror',e=>errors.push(e.message));
const url='http://127.0.0.1:8765/web/editor.html';
async function shot(name){await page.screenshot({path:path.join(out,name+'.png')});screens.push(name+'.png');}
async function state(v){await page.waitForFunction(v=>document.querySelector('#physical-connect').dataset.state===v,v,{timeout:15000});checks++;}
async function choose(s='ready'){await page.evaluate(s=>window.__u41scenario=s,s);await page.locator('#midi-permission').click();await page.locator('#physical-input').selectOption('u41-input');await page.locator('#physical-output').selectOption('u41-output');}
await page.goto(url);await shot('01-disconnected');assert.equal(await page.evaluate(()=>__u41sent.length),0);checks++;
await page.evaluate(()=>__u41scenario='permission-wait');await page.locator('#midi-permission').click();await state('requesting-permission');await shot('02-permission-simulated');await page.locator('#physical-cancel').click();await page.evaluate(()=>__u41permission());await state('disconnected');assert.equal(await page.evaluate(()=>__u41sent.length),0);checks++;
await page.evaluate(()=>__u41scenario='deny');await page.locator('#midi-permission').click();await state('error');await shot('03-permission-denied');
await choose('unsupported');await page.locator('#connect').click();await state('unsupported');await shot('04-unsupported-simulated');
await choose('slow-sync');await page.locator('#connect').click();await state('synchronizing');await shot('05-synchronizing-simulated');await state('ready');await shot('06-readonly-ready-simulated');
assert.equal(await page.locator('#p-sound').evaluate(e=>e.inert),true);checks++;
await page.locator('button[data-tab=samples]').click();await shot('07-samples-upload-unavailable');
await page.evaluate(()=>__u41access.onstatechange({port:{id:'u41-input',state:'disconnected'}}));await state('disconnected');await shot('08-disconnected-stale');
await choose();await page.locator('#connect').click();await state('ready');checks++;
await page.setViewportSize({width:390,height:844});await shot('09-mobile-readonly-simulated');assert.ok(await page.evaluate(()=>document.documentElement.scrollWidth<=document.documentElement.clientWidth+1));checks++;
await page.locator('#physical-cancel').click();await state('disconnected');
await page.setViewportSize({width:1440,height:900});
// Actual UI cancellation at both response boundaries, then explicit reconnect.
await choose('slow');await page.locator('#connect').click();await state('identifying');await shot('11-identifying-simulated');await page.locator('#physical-cancel').click();await state('disconnected');
await choose('slow-sync');await page.locator('#connect').click();await state('synchronizing');await page.locator('#physical-cancel').click();await state('disconnected');
await choose('short-info');await page.locator('#connect').click();await state('unsupported');checks++;
await choose();await page.locator('#connect').click();await state('ready');
assert.ok(await page.evaluate(()=>__u41sent.every(d=>CGPhysical.allowed([d[4],d.slice(5,-1)]))));checks++;
await page.locator('#physical-cancel').click();await state('disconnected');
await page.evaluate(()=>Object.defineProperty(navigator,'requestMIDIAccess',{value:undefined,configurable:true}));await page.locator('#midi-permission').click();await state('unsupported');await shot('12-unsupported-browser');
await page.goto(url+'?mock=1');await page.locator('#connect').click();await page.waitForFunction(()=>document.querySelector('#groups').children.length>0);await shot('10-existing-mock-editor');checks++;
await page.goto('http://127.0.0.1:8765/web/emu/index.html');await shot('13-emulator-start-not-connected');checks++;
results.push({checks,errors,screens,scope:'actual browser with deterministic SIMULATED MIDI adapter; no hardware connection'});
fs.writeFileSync(path.join(out,'results.json'),JSON.stringify(results,null,2));await browser.close();assert.deepEqual(errors,[]);console.log(JSON.stringify(results));
