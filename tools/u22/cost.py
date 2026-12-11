#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,subprocess,time,resource,json,argparse,statistics
p=argparse.ArgumentParser();p.add_argument('--evidence',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();assert not a.out.exists();a.out.mkdir(parents=True);r={'scope':'native complete UI fixture incl output/file I/O; not isolated graphics or target timing','repeats':3,'profiles':{}}
for name in ['parent','on']:
 records=[]
 for n in range(3):
  d=a.out/f'{name}-{n}';d.mkdir();before=resource.getrusage(resource.RUSAGE_CHILDREN);t=time.perf_counter();q=subprocess.run([a.evidence/name/'mapped-native',d],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE);wall=time.perf_counter()-t;after=resource.getrusage(resource.RUSAGE_CHILDREN);assert q.returncode==0,q.stderr
  records.append({'wall_seconds':wall,'child_user_seconds':after.ru_utime-before.ru_utime,'child_system_seconds':after.ru_stime-before.ru_stime})
 r['profiles'][name]={'runs':records,'median_wall_seconds':statistics.median(v['wall_seconds'] for v in records)}
(a.out/'results.json').write_text(json.dumps(r,indent=2)+'\n');print(json.dumps(r))
