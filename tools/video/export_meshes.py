"""Step 1 of the assembly video: the parts of the FreeCAD model as triangles.

    freecadcmd tools/video/export_meshes.py

Writes, in the folder given by VIDEO_WORK (default: the system temporary
folder + /reef-colorimeter-video): meshes.bin (the triangles of each part, in
the position it has in the assembled model) and model.json (the parameters of
the spreadsheet and the bounding box of each part), which make_video.py reads.
"""
import json
import os
import struct
import tempfile

import FreeCAD as App

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) if "__file__" in globals() else os.getcwd()
WORK = os.environ.get("VIDEO_WORK") or os.path.join(tempfile.gettempdir(), "reef-colorimeter-video")
PARTS = ["Hood", "Sled", "PlateVial", "PlateRedSea", "PlateColombo", "Diffuser", "Hat", "BoardHolder",
         "TopDeck", "TopPanel", "BatteryTray"]

os.makedirs(WORK, exist_ok=True)
doc = App.openDocument(os.path.join(ROOT, "cad", "reef_colorimeter_chamber.FCStd"))
sheet = doc.getObject("Params")
params = {}
for row in range(1, 400):
    alias = sheet.getAlias("B%d" % row)
    if alias:
        try:
            params[alias] = float(sheet.get(alias))
        except Exception:
            pass

model = {"params": params, "parts": {}}
with open(os.path.join(WORK, "meshes.bin"), "wb") as out:
    for name in PARTS:
        obj = doc.getObject(name)
        if obj is None:
            continue
        # fine enough for round holes to look round, coarse enough to render fast
        verts, faces = obj.Shape.tessellate(0.15)
        bb = obj.Shape.BoundBox
        model["parts"][name] = {"triangles": len(faces), "min": [bb.XMin, bb.YMin, bb.ZMin], "max": [bb.XMax, bb.YMax, bb.ZMax]}
        encoded = name.encode()
        out.write(struct.pack("<I", len(encoded)) + encoded + struct.pack("<I", len(faces)))
        for a, b, c in faces:
            for i in (a, b, c):
                v = verts[i]
                out.write(struct.pack("<3f", v.x, v.y, v.z))
with open(os.path.join(WORK, "model.json"), "w") as f:
    json.dump(model, f, indent=1)
print("EXPORTED", {k: v["triangles"] for k, v in model["parts"].items()})
os._exit(0)
