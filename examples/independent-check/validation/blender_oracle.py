"""Run using blender -b --factory-startup --disable-autoexec --python ... -- fixture.json."""
import bmesh,json,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from mesh_oracle import shell
results=[]
for dims in json.loads(Path(sys.argv[-1]).read_text()):
    vertices,faces=shell(*dims)
    mesh=bmesh.new()
    try:
        verts=[mesh.verts.new(p) for p in vertices]
        for tri in faces:
            mesh.faces.new([verts[i] for i in tri])
        assert all(e.is_manifold for e in mesh.edges)
        mesh.normal_update()
        results.append([sum(f.calc_area() for f in mesh.faces),mesh.calc_volume(signed=True)])
    finally:
        mesh.free()
print("ORACLE_JSON="+json.dumps(results,separators=(",",":")))
