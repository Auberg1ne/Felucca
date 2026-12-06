#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Matched native foreground drawing cost, not LCD bandwidth or FM1 timing."""
import argparse,pathlib,subprocess,json,statistics
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='acf7bcf1585a06c2dd87d04f8f0814c5f0de0828'
s=r'''
#include <time.h>
#define UI_TEST_NO_MAIN 1
#include "UI_SOURCE"
static unsigned long long stamp(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (unsigned long long)t.tv_sec*1000000000+t.tv_nsec;}
int main(void){
 ui_power_on();ui.home=0;for(unsigned p=0;p<NPAGES;p++)if(PAGES[p].graph==GR_STORM){ui.page=p;break;}g2_init(&g2_ui);g2_ui.available=1;g2_ui.view.state=GA_PLAYING;
 unsigned long long elapsed[2];
 for(unsigned mode=0;mode<2;mode++){
  unsigned long long before=stamp();
  for(unsigned n=0;n<512;n++){fm1_ms+=101;g2_ui.view.ms=fm1_ms;g2_ui.view.config=g2_ui.desired;if(mode){g2_ui.desired.energy=n%128;ui.force=1;}ui_draw_page(0);}
  elapsed[mode]=stamp()-before;
 }
 printf("%.3f %.3f\n",(double)elapsed[0]/512,(double)elapsed[1]/512);return 0;
}
'''
f=['-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
for name,tree in [('parent',b),('p12',r)]:
 src=o/(name+'.c');src.write_text(s.replace('UI_SOURCE',str(tree/'tests/ui_test.c')));cmd=['cc','-Os','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests',*f,str(src),'-lm','-o',str(o/name)];q=subprocess.run(cmd,cwd=tree,capture_output=True,text=True);(o/(name+'-build.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(cmd));assert not q.returncode,q.stderr
res={'unit':'ns/foreground draw, native LCD stub, no sanitizer','raw':{'parent':[],'p12':[]}}
for rep in range(5):
 for name in (['parent','p12'] if rep%2 else ['p12','parent']):
  text=subprocess.check_output([o/name],text=True).strip();res['raw'][name].append(list(map(float,text.split())))
res['median']={n:{'idle':statistics.median(v[0] for v in rows),'forced_edit':statistics.median(v[1] for v in rows)} for n,rows in res['raw'].items()};(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print(json.dumps(res,indent=2))
