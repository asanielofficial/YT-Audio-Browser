#!/usr/bin/env python3
"""Generates src/theme_data.h from themes.json (Classic Look). Run from the repo root."""
import json
d = json.load(open('themes.json'))
tok = ['face','window','text','light','shadow','dark','edge','border','selection','selectionText',
       'title1','title2','titleText','wave','buttonTop','buttonBottom','hover']
fxn = ['radius','titleRadius','gloss','innerHighlight','glow','titleSheen','windowSheen','windowGradient',
       'selectionLift','selectionSink','selectionOutline','selectionRim','selectionGloss','inactiveSelection','fieldShade']
h = lambda s: '0x' + s.lstrip('#').upper()
o = ['// Generated from themes.json by scripts/gen_theme_data.py. Do not edit by hand.',
     '#pragma once', '#include <cstdint>', '', 'namespace ytb { namespace theme { namespace data {', '',
     f'constexpr int kTokenCount = {len(tok)};', f'constexpr int kEffectCount = {len(fxn)};',
     '// Token order: ' + ', '.join(tok),
     '// Effect order: ' + ', '.join(fxn),
     'struct RawTheme { const char *id; const char *name; const char *style; uint32_t light[kTokenCount]; uint32_t dark[kTokenCount]; };',
     'struct RawColour { const char *id; const char *name; uint32_t value; };', '',
     'constexpr RawTheme kThemes[] = {']
for t in d['themes']:
    L = ', '.join(h(t['light'][k]) for k in tok); D = ', '.join(h(t['dark'][k]) for k in tok)
    o += [f'    {{"{t["id"]}", "{t["name"]}", "{t["style"]}",', f'     {{{L}}},', f'     {{{D}}}}},']
o += ['};', f'constexpr int kThemeCount = {len(d["themes"])};', '',
      '// Per style (bevel, gel, glass)', 'constexpr float kEffects[3][kEffectCount] = {']
for s in ['bevel','gel','glass']:
    o.append('    {' + ', '.join(repr(float(d['effects'][s][k])) + 'f' for k in fxn) + '},')
o += ['};', '', 'constexpr RawColour kColours[] = {']
for c in d['colours']:
    o.append(f'    {{"{c["id"]}", "{c["name"]}", {h(c["value"])}}},')
o += ['};', f'constexpr int kColourCount = {len(d["colours"])};', '', '}}} // namespace ytb::theme::data', '']
open('src/theme_data.h','w').write('\n'.join(o))
