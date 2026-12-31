"""Turns the Blender models into what the Unreal project uses: one small GLB per bone, one per prop, and a table of where each belongs.
Every armour plate belongs to exactly one bone, so the soldier needs no skeletal mesh: the game moves the parts itself.
Run with Python 3 and numpy:  python split_models.py <folder with Trooper.glb, Arms.glb, Scenery.glb>"""
import json, os, struct, sys
import numpy as np
SRC = sys.argv[1]; HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, "Models")
BONES = "hips chest head armR foreR handR armL foreL handL legR shinR footR legL shinL footL gun".split()
USED = [b for b in BONES if not b.startswith("hand")]
KITS = ["Body", "Vanguard", "Rusher", "Marksman"]
TYPES = {5126: "<f4", 5125: "<u4", 5123: "<u2", 5121: "u1"}; WIDE = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}

def read(path):
    raw = open(path, "rb").read(); n = struct.unpack_from("<I", raw, 12)[0]; g = json.loads(raw[20:20 + n]); data = raw[28 + n:]
    def get(i):
        a = g["accessors"][i]; v = g["bufferViews"][a["bufferView"]]; k = WIDE[a["type"]]; t = np.dtype(TYPES[a["componentType"]]); at = v.get("byteOffset", 0) + a.get("byteOffset", 0)
        assert not v.get("byteStride") or v["byteStride"] == k * t.itemsize
        return np.frombuffer(data, t, a["count"] * k, at).reshape(-1, k)
    return g, get

def write(name, prims):
    """prims: {material: (positions, normals, triangles)}, metres, Y up"""
    blob = b""; views = []; acc = []; out = []; mats = []
    def put(a, kind, target, extra=None):
        nonlocal blob
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": a.nbytes, "target": target}); acc.append({"bufferView": len(views) - 1, "componentType": 5126 if a.dtype == np.float32 else 5125, "count": len(a), "type": kind, **(extra or {})}); blob += a.tobytes(); blob += b"\0" * (-len(blob) % 4); return len(acc) - 1
    for m, (p, n, t) in prims.items():
        uv = np.stack([p[:, 0] + p[:, 2] * .7, p[:, 1]], 1) * 2.0  # simple planar mapping, enough for brushed detail
        p, n, uv = (np.ascontiguousarray(a, np.float32) for a in (p, n, uv)); mats.append({"name": m, "pbrMetallicRoughness": {"baseColorFactor": [.5, .5, .5, 1]}})
        out.append({"attributes": {"POSITION": put(p, "VEC3", 34962, {"min": p.min(0).tolist(), "max": p.max(0).tolist()}), "NORMAL": put(n, "VEC3", 34962), "TEXCOORD_0": put(uv, "VEC2", 34962)}, "indices": put(t.reshape(-1, 1).astype(np.uint32), "SCALAR", 34963), "material": len(mats) - 1})
    g = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": name}], "meshes": [{"name": name, "primitives": out}], "materials": mats, "accessors": acc, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}
    j = json.dumps(g, separators=(",", ":")).encode(); j += b" " * (-len(j) % 4)
    open(os.path.join(OUT, name + ".glb"), "wb").write(struct.pack("<4sII", b"glTF", 2, 28 + len(j) + len(blob)) + struct.pack("<I4s", len(j), b"JSON") + j + struct.pack("<I4s", len(blob), b"BIN\0") + blob)
    q = np.concatenate([v[0][np.unique(v[2])] for v in prims.values()])[:, [0, 2, 1]] * 100  # to Unreal: X forward, Y right, Z up, cm
    return q.min(0), q.max(0) - q.min(0)

def pack(p, n, t):
    keep, back = np.unique(t, return_inverse=True); return p[keep], n[keep], back.reshape(-1, 3)
def add(prims, m, v):
    if m in prims: a = prims[m]; v = (np.concatenate([a[0], v[0]]), np.concatenate([a[1], v[1]]), np.concatenate([a[2], v[2] + len(a[0])]))
    prims[m] = v

os.makedirs(OUT, exist_ok=True); [os.remove(os.path.join(OUT, f)) for f in os.listdir(OUT) if f.endswith(".glb")]
rows, props, total, bodies = [], [], 0, {}
g, get = read(os.path.join(SRC, "Trooper.glb")); skin = g["skins"][0]; names = [g["nodes"][j]["name"] for j in skin["joints"]]; inv = get(skin["inverseBindMatrices"]).reshape(-1, 4, 4); joint = {n: -inv[i][3, :3] for i, n in enumerate(names)}
for i, n in enumerate(names): assert np.allclose(inv[i][:3, :3], np.eye(3), atol=1e-4), n
for node in g["nodes"]:
    if "mesh" not in node: continue
    kit = KITS.index(node["name"]); found = {}
    for pr in g["meshes"][node["mesh"]]["primitives"]:
        at = pr["attributes"]; p, n, j, w = (get(at[k]) for k in ("POSITION", "NORMAL", "JOINTS_0", "WEIGHTS_0")); t = get(pr["indices"]).reshape(-1, 3).astype(int); m = g["materials"][pr["material"]]["name"].split(".")[0]
        own = np.array([names.index("chest") if kit == 3 and names[a] == "hips" else a for a in j[np.arange(len(j)), w.argmax(1)]])  # the cloak hangs from the chest
        tri = np.sort(own[t], 1)[:, 1]
        for b in np.unique(tri): add(found.setdefault(names[b], {}), m, pack(p - joint[names[b]], n, t[tri == b]))
    bodies[kit] = found
# What a class wears is one piece with the body part under it: half as many things to move and draw for every soldier
for kit in (1, 2, 3):
    for b in USED:
        whole = dict(bodies[0].get(b, {})); worn = bodies[kit].get(b, {})
        for m, v in worn.items(): add(whole, m, v)
        if not whole: continue
        name = "SM_{}_{}".format(KITS[kit if worn else 0], b[0].upper() + b[1:]); lo, size = write(name, whole); total += sum(len(v[2]) for v in whole.values()); rows.append((name, USED.index(b), kit - 1, lo, size))
for f in ("Arms.glb", "Scenery.glb"):
    g, get = read(os.path.join(SRC, f))
    for node in g["nodes"]:
        if "mesh" not in node: continue
        assert not ({"rotation", "scale", "translation", "matrix"} & set(node)), node["name"]; prims = {}
        for pr in g["meshes"][node["mesh"]]["primitives"]: add(prims, g["materials"][pr["material"]]["name"].split(".")[0], pack(get(pr["attributes"]["POSITION"]), get(pr["attributes"]["NORMAL"]), get(pr["indices"]).reshape(-1, 3).astype(int)))
        name = "SM_" + node["name"]; lo, size = write(name, prims); props.append((name, lo, size))
f3 = lambda v: "{ " + ", ".join("%.2ff" % x for x in v) + " }"
with open(os.path.join(HERE, "..", "Source", "Frames", "BLModels.inl"), "w", newline="\n") as o:
    o.write("// Made by ArtSource/split_models.py. Centimetres, X forward, Y right, Z up.\n// name, bone, class, lowest corner and size measured from the bone\nstatic const FBLBodyPart GBodyParts[] =\n{\n")
    for n, b, k, lo, s in rows: o.write('\t{ TEXT("%s"), %d, %d, %s, %s },\n' % (n, b, k, f3(lo), f3(s)))
    o.write("};\n\n// where each bone sits when the soldier stands still, measured from between the feet\nstatic const FVector GBoneRest[] =\n{\n")
    for b in USED: v = joint[b][[0, 2, 1]] * 100; o.write("\tFVector(%.2f, %.2f, %.2f), // %s\n" % (*v, b))
    o.write("};\n\n// hands, scenery and loose props: lowest corner and size measured from their own origin\nstatic const FBLModelFit GModelFits[] =\n{\n")
    for n, lo, s in props: o.write('\t{ TEXT("%s"), %s, %s },\n' % (n, f3(lo), f3(s)))
    o.write("};\n")
print(len(rows), "body parts,", len(props), "props,", total, "triangles")
