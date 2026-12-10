#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Verify extraction, source checksums and the actual local launcher; never publishes."""
import pathlib,zipfile,subprocess,re,urllib.request,json,hashlib,time,argparse
p=argparse.ArgumentParser();p.add_argument('archive');p.add_argument('extract');a=p.parse_args();arc=pathlib.Path(a.archive);dst=pathlib.Path(a.extract);dst.mkdir(exist_ok=False,parents=True)
with zipfile.ZipFile(arc) as z:
 assert z.testzip() is None
 for name in z.namelist():
  path=pathlib.PurePosixPath(name);assert not path.is_absolute() and '..' not in path.parts
 z.extractall(dst)
roots=[p for p in dst.iterdir() if p.is_dir()];root=roots[0] if len(roots)==1 and (roots[0]/'start-review.py').exists() else dst
for line in (root/'SHA256SUMS').read_text().splitlines():
 h,f=line.split('  ',1);assert hashlib.sha256((root/f).read_bytes()).hexdigest()==h,f
proc=subprocess.Popen(['python3','start-review.py','--review','--no-browser','--port','0'],cwd=root,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
try:
 line=proc.stdout.readline();url=re.search(r'http://127\.0\.0\.1:\d+/review.html',line).group();base=url.removesuffix('review.html')
 for rel in ['review.html','editor.html?mock=1','review-data/native-page-inventory.json','review-data/report.md','review-assets/web-contact-sheet.jpg','review-assets/fx-contact-sheet.jpg','review-assets/storm-contact-sheet.jpg','review-assets/native-contact-sheet.jpg','concepts/storm-main.svg','fonts/InterTight.ttf']:
  with urllib.request.urlopen(base+rel) as response:assert response.status==200
 print(json.dumps({'result':'PASS','archive':str(arc),'sha256':hashlib.sha256(arc.read_bytes()).hexdigest(),'bytes':arc.stat().st_size,'extracted':str(root),'source_checksums':'all verified','actual_launcher':'127.0.0.1 ephemeral port / --review','routes':10,'audio':'not bundled'}))
finally:proc.terminate();proc.wait(timeout=5)
