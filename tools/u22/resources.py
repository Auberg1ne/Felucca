#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse,pathlib,json,subprocess,hashlib
p=argparse.ArgumentParser();p.add_argument('--evidence',type=pathlib.Path,required=True);p.add_argument('--parent-tree',type=pathlib.Path,required=True);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[2];o=a.evidence.resolve();result={}
for name,tree in [('parent',a.parent_tree.resolve()),('off-parent',a.parent_tree.resolve()),('off',r),('on',r)]:
 cmd=json.loads((o/('native-'+name+'-command.json')).read_text());cmd+=['-DU21_RESOURCE=1','-ffile-prefix-map='+str(tree)+'=/firmware-source','-ffile-prefix-map='+str(r)+'=/firmware-source','-ffile-prefix-map='+str(o/name)+'=/ui-fixture']
 cmd[cmd.index('-o')+1]=str(o/name/'mapped-native');q=subprocess.run(cmd,cwd=tree,capture_output=True,text=True);(o/('mapped-'+name+'.log')).write_text(q.stdout+q.stderr);assert q.returncode==0,q.stderr
 (o/('mapped-'+name+'-command.json')).write_text(json.dumps(cmd))
 sections=subprocess.check_output(['size','-A',o/name/'mapped-native'],text=True);hashes={}
 for sect in ['.text','.rodata','.data','.data.rel.ro']:
  dest=o/name/(sect[1:]+'.bytes');subprocess.run(['objcopy','--dump-section',sect+'='+str(dest),o/name/'mapped-native'],check=True,capture_output=True);hashes[sect]=hashlib.sha256(dest.read_bytes()).hexdigest()
 result[name]={'sections':sections,'section_sha256':hashes}
assert result['off-parent']['section_sha256']==result['off']['section_sha256']
assert result['off-parent']['sections'].splitlines()[1:]==result['off']['sections'].splitlines()[1:]
def amounts(name):
 return {x.split()[0]:int(x.split()[1]) for x in result[name]['sections'].splitlines()[1:] if len(x.split())==3 and x.split()[1].isdigit()}
a,b=amounts('parent'),amounts('on')
for section in ['.data','.bss','.pool']:assert a.get(section,0)==b.get(section,0),(section,a.get(section),b.get(section))
result['enabled_delta']={k:b.get(k,0)-a.get(k,0) for k in ['.text','.rodata','.data.rel.ro','.data','.bss','.pool']}
result['disabled_identity']='Exact text/rodata/data/readonly relocation sections and all section sizes'
(o/'mapped-resources.json').write_text(json.dumps(result,indent=2)+'\n');print(result['disabled_identity'])
