#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read existing Codespaces target evidence; never build, install or modify it.
Output is private review evidence, not a redistributable firmware release.
"""
import argparse, hashlib, json, os, pathlib, re, shutil, subprocess, tarfile

def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def differences(a, b):
    n = min(len(a), len(b)); count = sum(x != y for x, y in zip(a, b)) + abs(len(a)-len(b))
    runs = []; i = 0
    while i < n:
        if a[i] == b[i]: i += 1; continue
        start = i
        while i < n and a[i] != b[i]: i += 1
        if len(runs) < 128:
            runs.append({'offset': start, 'length': i-start, 'a_hex': a[start:min(i,start+32)].hex(), 'b_hex': b[start:min(i,start+32)].hex()})
    return {'size_a':len(a), 'size_b':len(b), 'different_bytes':count,
            'first_128_runs':runs, 'tail_length_difference':abs(len(a)-len(b)),
            'masked_bytes':0, 'metadata_explanation':'UNPROVEN: review linked sections and disassembly; date strings alone are not proof'}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--u1',type=pathlib.Path,required=True)
    p.add_argument('--historical',type=pathlib.Path,required=True)
    p.add_argument('--checkout',type=pathlib.Path,required=True)
    p.add_argument('--toolchain',type=pathlib.Path,default=os.environ.get('JIELI_TOOLCHAIN'))
    p.add_argument('--out',type=pathlib.Path,required=True)
    a=p.parse_args(); out=a.out.resolve()
    roots={'u1':a.u1.resolve(), 'historical':a.historical.resolve()}
    for r in roots.values():
        if not r.is_dir(): p.error('Evidence directory unavailable: '+str(r))
        if out==r or out.is_relative_to(r): p.error('Output must be outside input evidence')
    if out.exists() or out.with_suffix('.tar.gz').exists(): p.error('Output must be fresh')
    if not a.toolchain: p.error('Set actual JIELI_TOOLCHAIN or --toolchain; no guessed installation')
    tc=a.toolchain.resolve(); obj=tc/'common/bin/objdump'
    if not obj.is_file(): p.error('Missing installed objdump: '+str(obj))
    out.mkdir(parents=True); inventory=[]; apps={}; commands=[]
    allowed={'.json','.log','.txt','.map','.su'}
    for label,root in roots.items():
        apps[label]=[]
        for f in sorted(root.rglob('*')):
            if f.is_symlink() or not f.is_file(): continue
            # No SDK, compiler, sources, factory master or generated sample payloads.
            if f.name not in {'felucca.bin','felucca.elf','felucca.fwsc','ota.bin','felucca.ll','felucca_size.ll'} and f.suffix not in allowed: continue
            rel=f.relative_to(root); target=out/label/rel; target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(f,target)
            inventory.append({'file':str(target.relative_to(out)),'bytes':f.stat().st_size,'sha256':sha(f)})
            if f.name=='felucca.bin':
                b=f.read_bytes(); apps[label].append((str(target.relative_to(out)),b))
                dates=[{'offset':m.start(),'ascii':m.group().decode()} for m in re.finditer(rb'(?:Jan|Feb|Mar|Apr|May|Jun|Jul|Aug|Sep|Oct|Nov|Dec) [ 0-9][0-9] 20[0-9][0-9]',b)]
                target.with_suffix('.strings.json').write_text(json.dumps({'dates':dates,'anchors':{x:x.encode() in b for x in ['STORM','MEMORY','MORPH','SEQUENCE','STEP EDIT','CONDUCTOR','GESTURES']}},indent=2))
            if f.suffix=='.elf':
                for flag,name in [('-h','sections'),('-t','symbols'),('-d','disassembly')]:
                    q=subprocess.run([str(obj),flag,str(f)],capture_output=True,text=True)
                    target.with_suffix('.'+name+'.txt').write_text(q.stdout+q.stderr)
                    commands.append({'command':[str(obj),flag,str(f)],'exit':q.returncode})
    comparisons=[{'historical':x,'u1':y,**differences(b,c)} for x,b in apps['historical'] for y,c in apps['u1']]
    checkout=a.checkout.resolve(); provenance={}
    for args,name in [(['rev-parse','HEAD'],'head'),(['status','--porcelain'],'status'),(['submodule','status'],'submodules')]:
        q=subprocess.run(['git','-C',str(checkout),*args],capture_output=True,text=True)
        provenance[name]={'exit':q.returncode,'text':q.stdout+q.stderr}
    # These are files in the existing checkout, not proof of the earlier build's inputs.
    provenance['checkout_is_historical_build_proof']=False
    result={'status':'COLLECTED_REQUIRES_REVIEW','physical_qualification':False,'inventory':inventory,'objdump_commands':commands,'binary_comparisons':comparisons,'checkout':provenance,'missing_u1_app':not apps['u1'],'missing_historical_app':not apps['historical']}
    (out/'review.json').write_text(json.dumps(result,indent=2)+'\n')
    (out/'SHA256SUMS').write_text(''.join(f'{sha(f)}  {f.relative_to(out)}\n' for f in sorted(out.rglob('*')) if f.is_file()))
    archive=out.with_suffix('.tar.gz')
    with tarfile.open(archive,'w:gz') as t: t.add(out,arcname=out.name)
    print(json.dumps({'archive':str(archive),'sha256':sha(archive),'bytes':archive.stat().st_size,'status':result['status']}))
    return 0
if __name__=='__main__': raise SystemExit(main())
