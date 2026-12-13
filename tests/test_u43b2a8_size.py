#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import contextlib,io,json,pathlib,re,runpy,subprocess,tempfile,unittest
R=pathlib.Path(__file__).resolve().parents[1]
M=runpy.run_path(str(R/'tools/size_fns.py'));P='9a969c19ff8f369a27bfc7fb068651c59f62f57e'
def historical(rev,path):return subprocess.check_output(['git','show',rev+':'+path],cwd=R,text=True)
def fn(name,body='ret void'):
 return 'define internal void @'+name+'() #0 {\n '+body+'\n}\n'
class SizeTests(unittest.TestCase):
 def test_history(self):
  for rev in ['1f30fc1a8d21a9f0f253cf2f766a1a95a262838f','a0e7a3df89d1fe4ace20057bae38f5b2efe53caa',P]:
   s=historical(rev,'firmware/src/editor.c');names=M['definitions'](s)
   self.assertIn('ed_handle',names);self.assertNotIn('ed_handle_fg',names)
   self.assertEqual(historical(rev,'tools/size_fns.py'),(R/'tools/size_fns.py').read_text())
 def test_only_intended_new_name(self):
  before=set(M['definitions'](historical(P,'firmware/src/editor.c')))
  after=set(M['definitions']((R/'firmware/src/editor.c').read_text()))
  self.assertEqual(after-before,{'ed_handle_fg'});self.assertFalse(before-after)
 def test_preprocessing_both_branches_identical(self):
  with tempfile.TemporaryDirectory() as d:
   a=pathlib.Path(d)/'parent.c';a.write_text(historical(P,'firmware/src/editor.c'))
   for enabled in ['0','1']:
    def cpp(p):return subprocess.check_output(['cc','-E','-P','-x','c','-I'+str(R/'firmware/src'),'-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST='+enabled,str(p)],text=True)
    self.assertEqual(cpp(a),cpp(R/'firmware/src/editor.c'))
 def test_foreground_marking_and_isr_exclusion(self):
  fore=fn('fm1_main','call void @ed_service()\n ret void')+fn('ed_service','call void @ed_handle()\n ret void')+fn('ed_handle','call void @ed_handle_fg()\n ret void')+fn('ed_handle_fg')
  for edge in ['','call void @ed_handle_fg()','call void @ed_service()','store void ()* @ed_handle_fg, void ()** null']:
   ir=fore+fn('fm1_alnk0_irq')+fn('fm1_timer5_irq',edge+'\n ret void')
   with tempfile.TemporaryDirectory() as d:
    a=pathlib.Path(d)/'in.ll';b=pathlib.Path(d)/'out.ll';a.write_text(ir)
    with contextlib.redirect_stdout(io.StringIO()):M['main'](str(a),str(b))
    out=b.read_text();line=next(x for x in out.splitlines() if x.startswith('define internal void @ed_handle_fg('))
    self.assertEqual('minsize' in line,not bool(edge))
    for root in M['ISR_ROOTS']:
     self.assertNotIn('minsize',next(x for x in out.splitlines() if x.startswith('define internal void @'+root+'(')))
 def test_source_reference_boundary(self):
  refs=[]
  for p in (R/'firmware').rglob('*'):
   if p.suffix not in ['.c','.h','.S'] or 'engines' in p.parts:continue
   text=re.sub(r'/\*.*?\*/|//[^\n]*',' ',p.read_text(),flags=re.S)
   if re.search(r'\b(ed_handle_fg|ed_handle|ed_service)\b',text):refs.append(str(p.relative_to(R)))
  self.assertEqual(sorted(refs),['firmware/src/editor.c','firmware/src/main.c'])
if __name__=='__main__':unittest.main()
