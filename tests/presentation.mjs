// SPDX-License-Identifier: GPL-3.0-only
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';
const html=fs.readFileSync('site/editor.html','utf8');const ui=html.slice(html.indexOf('function labStatus('),html.indexOf('function refreshAll()'));
let writes=0;const nodes={};for(const id of ['lab-mode','lab-personality','connect']){let value='';nodes[id]={get textContent(){return value},set textContent(v){writes++;value=v}};}
const dataset=new Proxy({},{set(t,k,v){writes++;t[k]=v;return true}});const c=vm.createContext({document:{body:{dataset}},$:id=>nodes[id],setLabel:(n,s)=>{n.textContent=s},MOCK:true,MOD119_OFFLINE:true,SIM_READONLY:null,dev:null,lang:'en',t:k=>'translated:'+k});vm.runInContext(ui,c);let checks=0;
function run(){vm.runInContext('labReflect()',c);checks++;}
run();assert.equal(nodes['lab-mode'].textContent,'OFFLINE MOD119 · SILENT');assert.equal(nodes.connect.textContent,'Load offline editor');let n=writes;run();assert.equal(writes,n);checks++;
c.dev={dump:{engine:8,p:Array(119).fill(0)},info:{engines:Array(8).fill('-').concat('GRAIN'),stable:{count:119}},sel:2};c.dev.dump.p[103]=3;run();assert.equal(nodes['lab-personality'].textContent,'CH 3 / SHIMMER');assert.equal(dataset.personality,'3');n=writes;run();assert.equal(writes,n);checks++;
assert.match(vm.runInContext('labStatus("ready", "")',c),/Offline editor ready/);assert.equal(vm.runInContext('labStatus("error", "reason")',c),'translated:errorreason');checks+=2;
c.MOCK=false;c.MOD119_OFFLINE=false;c.SIM_READONLY='test';run();assert.equal(nodes['lab-mode'].textContent,'SIMULATOR · NOT READY');c.dev.readonly=true;run();assert.equal(nodes['lab-mode'].textContent,'SIMULATOR · READ ONLY');assert.match(vm.runInContext('labStatus("ready", "")',c),/READ ONLY/);checks+=2;
c.dev=null;run();assert.equal(nodes['lab-mode'].textContent,'SIMULATOR · NOT READY');c.SIM_READONLY=null;run();assert.equal(nodes['lab-mode'].textContent,'HARDWARE · NOT CONNECTED');checks+=2;
c.dev={dump:{engine:0,p:[]},info:{engines:['ANALOG']},sel:0};run();assert.equal(nodes['lab-mode'].textContent,'HARDWARE · CONNECTED');assert.equal(nodes['lab-personality'].textContent,'');checks+=2;
c.MOCK=true;c.MOD119_OFFLINE=false;run();assert.equal(nodes['lab-mode'].textContent,'HISTORICAL MOCK · SILENT');checks++;
const readonly=html.slice(html.indexOf('function renderReadonlyView()'),html.indexOf('async function pollSimulatorReadonly()'));assert.match(readonly,/labReflect\(\)/);checks++;
assert.doesNotMatch(ui,/rq\(|req\.|fetch\(|requestMIDIAccess|setInterval|setTimeout/);checks++;
console.log(JSON.stringify({result:'PASS',checks,unchanged_state_DOM_writes:0,readonly_ready_and_personality:'PASS',hardware_no_false_connected:'PASS',helper_transport_calls:0}));
