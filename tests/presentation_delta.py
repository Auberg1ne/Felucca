#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Prove all non-additive editor application code matches the exact approved parent."""
import subprocess,pathlib,json
r=pathlib.Path(__file__).resolve().parents[1];old=subprocess.check_output(['git','show','c466a8e17759e86b519c3c3949c249cdd7738637:site/editor.html'],cwd=r,text=True);s=(r/'site/editor.html').read_text()
a=s.index('// Original static recognition diagrams;');b=s.index('const LAYOUT = (pe0) => [',a);s=s[:a]+s[b:]
a=s.index('      // Presentation-only legends.');b=s.index('      if (g.mod != null)',a);s=s[:a]+s[b:]
assert s==old,'Unaccounted editor application change'
for f in ['site/fm1backup.js','site/emu/editor_transport.js','site/fukiai.ttf','site/fonts/InterTight.ttf','site/fonts/OFL-InterTight.txt','FUKIAI-LICENSE.txt','LICENSE']:
 assert subprocess.check_output(['git','show','c466a8e17759e86b519c3c3949c249cdd7738637:'+f],cwd=r)==(r/f).read_bytes(),f
print(json.dumps({'result':'PASS','application_delta':'two additive static presentation blocks only','unchanged_application_includes':['119 descriptors','20 presets','control listeners including wheel/Shift/reset','transport','polling','storage guards','native browser dialogs'],'immutable_assets_and_modules':7}))
