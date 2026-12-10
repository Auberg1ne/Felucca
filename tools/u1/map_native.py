#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Map approved static concepts to P5.3 native renderers; imports no artwork or firmware."""
import argparse,pathlib,json,subprocess,re
ROOT=pathlib.Path(__file__).resolve().parents[2];VISUAL='54a915dde4ff737d99a5f45eb80749fe320e293d'
def locate(file,symbol):
 p=ROOT/file;text=p.read_text();clean=re.sub(r'/\*.*?\*/',lambda m:''.join('\n' if c=='\n' else ' ' for c in m.group()),text,flags=re.S);m=re.search(r'(?m)^static[^\n;]*\b'+re.escape(symbol)+r'\s*\([^;]*?\)\s*\{',clean);assert m,(file,symbol);return {'file':file,'symbol':symbol,'line':text[:m.start()].count('\n')+1}
def mapping(c):
 id=c['id'];title=c['title'];group=c['group'];classes=['safe_visual_adaptation'];data='Existing selected track/base parameter descriptors; preserve contextual K1–K4 and row selection.';method='Restyle existing foreground renderer with native canvas/font primitives; do not install SVG/PNG.'
 file='firmware/src/ui_draw.c';sym='draw_columns';priority=6
 if group=='fx':
  priority=4;data='Selected track DIST/INSERT/SLICER and sends; song.g global effect settings; ins_desc type-dependent labels.';classes=['immediately_reusable_existing_renderer','requires_new_native_rendering_logic','requires_target_resource_qualification'];method='Retain four physical controls; optional sparse static recognition geometry. No live meter, new bypass or invented serial master chain.'
  if title.startswith('INSERT'):file='firmware/src/ui_graph.c';sym='graph_insert'
  elif title in ('FX','SLICER'):file='firmware/src/ui_graph.c';sym='graph_fx'
 elif group=='storm':
  priority=5;file='firmware/src/ui_grainstorm_draw.c';sym={'MEMORY':'gb_draw','MORPH':'gx_draw','SEQUENCE':'gy_draw','STEP EDIT':'gy_draw','FOCUS':'gf_draw','CONDUCTOR':'gm_draw','GESTURES':'ge_draw','RELATION':'g2_relation_draw'}.get(title,'g2_draw');data='Existing coherent g2_ui.view snapshot, freshness, command/result and draft-vs-confirmed state; never read ga/gx/gy directly from foreground.';classes=['immediately_reusable_existing_renderer','safe_visual_adaptation','requires_target_resource_qualification'];method='Reuse g2_graph caching, finished-canvas blit and existing acknowledged controls. Static diagram states must become actual state-driven UI; no simulated activity.'
 elif group=='diagnostic':
  priority=6;file='firmware/src/grainstorm_t3_view.h';sym='draw_t3_home';classes=['immediately_reusable_existing_renderer'];data='fm1_t3_view via t3_line: unavailable/invalid/fresh semantics, calibrated-bound gate.';method='Keep engineering readout separate from musical HOME. Preserve numerical safety meanings and default-off gate.'
 elif group=='confirmation' or 'confirm' in id:
  priority=6;sym='draw_confirm';data='ui.confirm and confirm_text; existing OCT−/OCT+ workflow.';classes=['immediately_reusable_existing_renderer'];method='Preserve action wording, cancellation, stopped-only writes and source-backed button assignments.'
 elif group=='home':
  priority=2;file='firmware/src/home_scientists.c';sym='draw_scientists_home';classes=['illustrative_only','requires_new_native_rendering_logic','requires_target_resource_qualification'];data='Existing home_level_read after post-join publication; per-track type and sequencer status with defined freshness. Artwork rights are a separate gate.';method='Current sprites/render lifecycle can be retained; proposed vial/particle/steam study is not native code. Dirty rectangles, lcd_sync and bounded foreground-only cadence required.'
  if id=='boot':file='firmware/src/ui_draw.c';sym='draw_splash';data='Existing startup state and splash assets; no new animation data.'
 elif id.startswith(('edit-','personality-')) or title in ('GRAIN 1','GRAIN 2','ENV','LFO','SAMPLE SOURCE'):
  priority=2 if id.startswith(('edit-','personality-')) or title.startswith('GRAIN') else 3;file='firmware/src/grain_edit_grid.c';sym='draw_grain_grid';classes=['immediately_reusable_existing_renderer','safe_visual_adaptation'];data='page_param_id, grain_edit_row, param_desc_of; TYPE103, B104, C105, D118; actual selected track.';method='Retain two GRAIN pages/three rows, ENV two rows, LFO three rows and physical assignments; adapt well colors and value hierarchy using existing AF_S/AF_M.'
 elif title=='MOD':
  priority=3;file='firmware/src/grain_edit_grid.c';sym='draw_matrix_visuals';data='mod_ui_slot, four existing route triplets, signed AMT −64..63; mod_dst_name resolves personality and SPRD/V-SPRD.'
 elif title=='MIXER':file='firmware/src/mixer_visuals.c';sym='draw_mixer_visuals';data='Existing selected-track LEVEL/PAN/REV/MUTE; ALGORITHM selects track, not four-track knob remapping.'
 elif title=='CLOCK':file='firmware/src/clock_visuals.c';sym='draw_clock_visuals';data='song.g BPM/SWING/CLOCK and existing sequencer beat publication; no new clock.'
 elif id.startswith('menu-') or id.startswith('system-'):
  file='firmware/src/ui_menu.c';sym='draw_menu';data='menu_visible, menu_get, selected menu tab/row, existing preference IDs and action state.'
  if 'calibration' in id:file='firmware/src/ui_input.c';sym='setup_show';data='panel_setup PRESS/TURN RIGHT; timeout and key-cancel restore existing mapping.'
 elif title.endswith('NAME'):file='firmware/src/ui_name.c';sym='name_draw';data='Existing nm edit buffer, 12-char limit, save/rename and stopped-only commits.'
 elif id.startswith('layer-') or title=='EUCLID':file='firmware/src/ui_layer.c';sym='draw_layer';data='Existing held/latch layer, key map and context-dependent layer_knob.'
 elif title in ('STEP','DETAIL'):file='firmware/src/ui_graph.c';sym='graph_roll';data='Selected track/cursor, step flags and detail fields; preserve source edit/record behavior.'
 elif title=='AUTOMATION':file='firmware/src/ui_graph.c';sym='graph_events';data='Existing event row context, busy protection and effective/base values.'
 elif title in ('USER','PRESETS','PHRASES','PROJECT','SONG'):
  file='firmware/src/ui_graph.c';sym={'USER':'graph_user','PHRASES':'graph_pats','PROJECT':'graph_slots','SONG':'graph_song','PRESETS':'graph_browse'}[title];data='Native source bank (four GRAIN factories, 32 users), pattern/project ownership guards and selected context; not twenty review presets.'
 return {'concept':id,'title':title,'reference_state':c['state'],'priority':priority,'classifications':classes,'renderer':locate(file,sym),'required_data':data,'method':method,'target_resource_cost':'UNMEASURED; link after each native slice','firmware_changed_in_U1':False}
def main():
 p=argparse.ArgumentParser();p.add_argument('--visual-tree',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=a.visual_tree,text=True).strip()==VISUAL
 d=json.loads((a.visual_tree/'design/native-page-inventory.json').read_text());m=[mapping(c) for c in d['concepts']];a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_text(json.dumps({'firmware_parent':'3d4ef1b5067a6444a0bf8f864bb9f620ccb49edb','visual_reference':VISUAL,'concept_count':len(m),'scope':'mapping only, no graphical assets/runtime integration','shared_first_slice':{'priority':1,'renderers':[locate('firmware/src/ui_draw.c','draw_head'),locate('firmware/src/gfx.c','palette_set'),locate('firmware/src/home_scientists.c','scientist_header'),locate('firmware/src/ui_menu.c','menu_head')],'data':'Existing selected-track context and coherent confirmed STORM header state; existing typography and cached redraw signatures.','method':'Adapt existing palette/foreground header; preserve saved palette identities and all input/navigation handlers.','planning_XIP_bytes':[0,2048],'planning_static_RAM_bytes':0,'planning_POOL_bytes':0,'planning_stack':'No new large local arrays; actual target frames/call chains must be measured.','estimates_are_not_target_measurements':True},'concepts':m},indent=2)+'\n');print('Mapped',len(m),'concepts, all renderer symbols present')
if __name__=='__main__':main()
