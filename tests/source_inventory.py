#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Validate complete PAGES extraction against pinned read-only reference archives.
Usage: python3 tests/source_inventory.py --references /path/containing/mod119/and/grainstorm-p53
Without references, validate committed coverage and generated source assets only.
"""
import argparse,pathlib,json,re,hashlib,subprocess
p=argparse.ArgumentParser();p.add_argument('--references',type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];d=json.loads((r/'design/native-page-inventory.json').read_text());checks=0
ids=[x['id'] for x in d['concepts']];assert len(ids)==len(set(ids));assert len(d['pages'])==59;assert len([p for p in d['pages'] if p['reference']=='mod119'])==47;checks+=3
for page in d['pages']:
 assert page['visibility'] in ['visible','excluded','conditional'];assert page.get('reason')
 if page['visibility']!='excluded':assert page['concepts'] and all(i in ids for i in page['concepts'])
 else:assert not page['concepts']
 checks+=2
for x in d['concepts']:
 assert (r/'site/concepts'/(x['id']+'.svg')).exists();assert x['source'];assert len(x['controls']) in [0,4];checks+=3
assert {p['title'] for p in d['pages'] if p['family']=='FAM_FX'}=={'FX','SLICER','INSERT','INSERT 2','DLY','REVERB','CHORUS'};checks+=1
assert len([x for x in d['concepts'] if x['id'].startswith('insert-')])==10 # INSERT 2 page + 9 types
assert len([p for p in d['pages'] if p['reference']=='grainstorm-p53'])==12;checks+=2
assert json.loads((r/'site/review-data/native-page-inventory.json').read_text())==d;checks+=1
for c in d['concepts']:
 if c['id'].startswith('menu-'):assert not any(row[0] in d['hidden_menu_rows'] for row in c['rows']);checks+=1
contracts=json.loads((r/'design/parameter-reference.json').read_text())['descriptors'];assert len(contracts)==119 and contracts[118]['symbol']=='P_GRC' and contracts[106]['min']==-50 and contracts[106]['max']==50;checks+=1
verified=[]
if a.references:
 for rel,h in d['source_sha256'].items():assert hashlib.sha256((a.references/rel).read_bytes()).hexdigest()==h,rel;verified.append(rel)
 for ref in ['mod119','grainstorm-p53']:
  t=(a.references/ref/'firmware/src/params.c').read_text();s=t.index('static const page_t PAGES[]');e=t.index('#define NPAGES',s);actual=[]
  for m in re.finditer(r'\{"([^"]+)",\s*(FAM_\w+),\s*(SC_\w+),\s*(GR_\w+),\s*\{([^}]+)\}\}',t[s:e]):
   title,fam,scope,graph,param=m.groups()
   if ref=='grainstorm-p53' and not graph.startswith('GR_STORM'):continue
   actual.append((title,fam,scope,graph,[x.strip() for x in param.split(',')]))
  expected=[(p['title'],p['family'],p['scope'],p['graph'],p['ids']) for p in d['pages'] if p['reference']==ref];assert actual==expected;checks+=1
 # Quoted semantics checked against source, not historical design proposals.
 t=(a.references/'mod119/firmware/src/params.c').read_text();assert '"HOLD", F_PCT' in t and '"MOTION", F_PCT' in t and '"INTERVAL", F_INT' in t;checks+=1
result={'result':'PASS','checks':checks,'page_definitions':len(d['pages']),'native_concepts':len(ids),'fx_pages':7,'storm_pages':12,'verified_source_files':verified,'target_or_hardware_test':False};print(json.dumps(result,indent=2))
