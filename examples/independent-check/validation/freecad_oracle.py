"""Optional external oracle with Python configured for FreeCAD; no active document is saved."""
import json,sys
from pathlib import Path
import FreeCAD as App
import Part
results=[]
for w,h,lx,ly,d in json.loads(Path(sys.argv[-1]).read_text()):
    material=Part.makeBox(w,h,d)
    missing=Part.makeBox(w-lx,h-ly,d,App.Vector(lx,ly,0))
    result=material.cut(missing).removeSplitter()
    assert result.isValid() and len(result.Solids)==1
    results.append([result.Area,result.Volume])
print("ORACLE_JSON="+json.dumps(results,separators=(",",":")))
