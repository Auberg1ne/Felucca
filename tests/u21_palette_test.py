#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,re,sys,json
r=pathlib.Path(__file__).resolve().parents[1];sys.path.insert(0,str(r/'tools'));import gen_ui_palettes as p
s=(r/'firmware/src/ui_laboratory.h').read_text();tokens={k:tuple(int(c,0) for c in v.split(',')) for k,v in re.findall(r'#define LAB_(\w+) RGB\(([^)]+)\)',s)}
_,d=p.derive(('LAB',tokens['ROAST'],tokens['GREEN'],tokens['CREAM'],tokens['TEAL'],tokens['AMBER']))
result=[]
for fg,bg,limit,why in p.CHECKS:
 value=p.contrast(d[fg],d[bg]);assert value>=limit,(why,value,limit)
 result.append({'pair':why,'contrast':value,'minimum':limit})
print(json.dumps({'status':'PASS','checks':len(result),'native_rgb':tokens,'contrasts':result},indent=2))
