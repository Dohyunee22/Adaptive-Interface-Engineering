"""Rebuild the browser's pixel layers from the shipping C++ renderer (C++17)."""
from pathlib import Path
import base64
import json
import os
import re
import struct
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as work:
    exe=Path(work)/'capture'
    subprocess.run([os.environ.get('CXX','c++'),'-std=c++17','-O2','-I'+str(root/'firmware/HapticKnobAutoTune'),str(root/'tools/arcade_assets.cpp'),'-o',str(exe)],check=True)
    out={}
    for line in subprocess.check_output([str(exe)],text=True).splitlines():
        name,w,h,hex_runs=line.split(' ',3)
        data=bytes.fromhex(hex_runs)
        out[name]=[int(w),int(h),base64.b64encode(data).decode()]
    target=root/'preview/arcade_pixels.js'
    source=target.read_text()
    result,n=re.subn(r'^const layers = .*?;$','const layers = '+json.dumps(out,separators=(',',':'))+';',source,flags=re.M,count=1)
    assert n==1
    target.write_text(result)
