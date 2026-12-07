#!/usr/bin/env python3
"""Rebuild fixed LCD drawing and WASM assets from the bundled sources."""
import array
import base64
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
fw = root/'firmware/HapticKnobAutoTune'
stub = root/'tests/board_stubs'
preview = root/'preview'
with tempfile.TemporaryDirectory() as private:
    work = Path(private)
    atlas = work/'atlas'
    atlas.mkdir()
    original = (fw/'AccessiblePanel.h').read_text()
    (work/'inspect-render.h').write_text(original.replace('class Renderer {','class Renderer {public:'))
    subprocess.run([os.environ.get('CXX','c++'),'-std=c++17','-O2','-I'+str(work),
                    '-I'+str(stub),'-I'+str(root/'tests/stubs'),'-I'+str(fw),
                    str(root/'tools/lcd_asset_geometry.cpp'),'-o',str(work/'capture')],check=True)
    subprocess.run([str(work/'capture')],cwd=work,check=True)

    def read(name):
     a=array.array('H');a.frombytes((atlas/name).read_bytes());return a
    def runs(name,skip=0):
     a=read(name);out=[];i=0
     while i<len(a):
      c=a[i];j=i+1
      while j<len(a) and a[j]==c:j+=1
      if c!=skip:out.extend((i,j-i,c))
      i=j
     return out
    def glyph(n,b=0):return runs('glyph%d_%d'%(n,b))
    fonts=[]
    for n in (12,18,24):
     s=(stub/'Fonts'/f'FreeSans{n}pt7b.h').read_text()
     b=re.search(r'Bitmaps\[\].*?=\s*\{(.*?)\};',s,re.S)[1]
     g=re.search(r'Glyphs\[\].*?=\s*\{(.*?)\};',s,re.S)[1]
     g=re.sub(r"//[^\n]*","",g)
     fonts.append(dict(bits=base64.b64encode(bytes(int(x,16) for x in re.findall(r'0x([\dA-Fa-f]+)',b))).decode(),glyphs=[[int(x.strip()) for x in v.split(',')] for v in re.findall(r'\{([^}]+)\}',g)]))
    s=(stub/'glcdfont.c').read_text(); classic=re.search(r'font\[\].*?=\s*\{(.*?)\};',s,re.S)[1]
    classic=re.sub(r'//[^\n]*|/\*.*?\*/','',classic,flags=re.S)
    classic=base64.b64encode(bytes(int(v,16) for v in re.findall(r'0x([a-fA-F\d]+)',classic))).decode()
    data=dict(boot=runs('boot',read('boot')[0]),bootBg=read('boot')[0],glyphs=[glyph(i) for i in range(15)],bars=[glyph(4,b) for b in range(6)],segments=[runs(f'seg{i}') for i in range(100)],dot=runs('dot'),classic=classic,fonts=fonts)
    packed=json.dumps(data,separators=(',',':'))
    lcd=preview/'lcd.js'
    code,count=re.subn(r'(?m)^const art = .+?;$',lambda match:'const art = '+packed+';',lcd.read_text(),count=1)
    assert count==1, "Missing LCD asset declaration"
    lcd.write_text(code)
    wasm = (root/'porting_kit/simulation/angle_replay.wasm').read_bytes()
    (preview/'core-data.js').write_text('// Byte-for-byte attachment angle_replay.wasm, encoded for double-click offline use.\nglobalThis.DialReplayWasm="'+base64.b64encode(wasm).decode()+'";\n')
