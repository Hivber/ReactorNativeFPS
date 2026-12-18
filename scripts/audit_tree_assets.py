#!/usr/bin/env python3
"""Read-only geometry/material/texture audit for the repository's existing tree GLBs."""
import json
import pathlib
import struct
import sys

FILES = (pathlib.Path("assets/model-pack/tree_animate.glb"),
         pathlib.Path("assets/model-pack/tree.glb"))

def read_glb(path):
    data = path.read_bytes()
    if len(data) < 20 or data[:4] != b"glTF":
        raise ValueError("invalid GLB header")
    version, length = struct.unpack_from("<II", data, 4)
    if version != 2 or length != len(data):
        raise ValueError(f"invalid GLB v{version} length")
    offset, doc, binary = 12, None, b""
    while offset + 8 <= len(data):
        size, kind = struct.unpack_from("<II", data, offset)
        offset += 8
        chunk = data[offset:offset + size]
        if len(chunk) != size:
            raise ValueError("truncated chunk")
        if kind == 0x4E4F534A:
            doc = json.loads(chunk.rstrip(b" \t\r\n\0").decode("utf-8"))
        elif kind == 0x004E4942:
            binary = chunk
        offset += size
    if doc is None:
        raise ValueError("missing JSON chunk")
    return doc, binary

def dimensions(data):
    if data.startswith(b"\x89PNG\r\n\x1a\n") and len(data) >= 24:
        return struct.unpack_from(">II", data, 16)
    if data.startswith(b"\xff\xd8"):
        i = 2
        while i + 4 <= len(data):
            if data[i] != 0xFF:
                i += 1
                continue
            marker = data[i + 1]
            i += 2
            if marker in (0xD8, 0xD9) or 0xD0 <= marker <= 0xD7:
                continue
            if i + 2 > len(data):
                break
            size = int.from_bytes(data[i:i + 2], "big")
            if size < 2 or i + size > len(data):
                break
            if marker in (0xC0,0xC1,0xC2,0xC3,0xC5,0xC6,0xC7,0xC9,0xCA,0xCB,0xCD,0xCE,0xCF):
                return (int.from_bytes(data[i+3:i+5], "big"),
                        int.from_bytes(data[i+5:i+7], "big"))
            i += size
    return None

def inspect(path):
    doc, binary = read_glb(path)
    accessors = doc.get("accessors", [])
    meshes = doc.get("meshes", [])
    primitives = [(mi, pi, p) for mi, m in enumerate(meshes)
                  for pi, p in enumerate(m.get("primitives", []))]
    unique_positions, unique_indices = set(), set()
    vertex_total = triangle_total = 0
    print(f"\n{path}: {path.stat().st_size:,} bytes")
    print(f"  nodes={len(doc.get('nodes', []))}, meshes={len(meshes)}, primitives={len(primitives)}, "
          f"animations={len(doc.get('animations', []))}, skins={len(doc.get('skins', []))}")
    for mi, pi, primitive in primitives:
        attrs = primitive.get("attributes", {})
        pos_id = attrs.get("POSITION")
        index_id = primitive.get("indices")
        vertices = accessors[pos_id].get("count", 0) if pos_id is not None else 0
        index_count = accessors[index_id].get("count", 0) if index_id is not None else 0
        mode = primitive.get("mode", 4)
        triangles = index_count // 3 if mode == 4 else 0
        vertex_total += vertices
        triangle_total += triangles
        if pos_id is not None: unique_positions.add(pos_id)
        if index_id is not None: unique_indices.add(index_id)
        print(f"    mesh[{mi}] primitive[{pi}]: vertices={vertices}, indices={index_count}, "
              f"triangles={triangles}, mode={mode}, material={primitive.get('material')}, "
              f"morphTargets={len(primitive.get('targets', []))}")
    unique_vertex_total = sum(accessors[i].get("count", 0) for i in unique_positions)
    unique_index_total = sum(accessors[i].get("count", 0) for i in unique_indices)
    print(f"  primitive totals: vertices(sum)={vertex_total:,}, triangles={triangle_total:,}; "
          f"unique POSITION vertices={unique_vertex_total:,}, unique indices={unique_index_total:,}")
    for i, material in enumerate(doc.get("materials", [])):
        pbr = material.get("pbrMetallicRoughness", {})
        slots = []
        for key in ("baseColorTexture","metallicRoughnessTexture","normalTexture","occlusionTexture","emissiveTexture"):
            if key in material: slots.append(key)
            elif key in pbr: slots.append(key)
        print(f"    material[{i}] alphaMode={material.get('alphaMode','OPAQUE')} "
              f"doubleSided={bool(material.get('doubleSided',False))} slots={','.join(slots) or 'none'}")
    views = doc.get("bufferViews", [])
    for i, image in enumerate(doc.get("images", [])):
        if "bufferView" not in image:
            print(f"    image[{i}] external URI (not embedded)")
            continue
        view = views[image["bufferView"]]
        start = view.get("byteOffset", 0)
        payload = binary[start:start + view["byteLength"]]
        print(f"    image[{i}] {image.get('mimeType','unknown')} {dimensions(payload)} "
              f"{len(payload):,} bytes")
    return doc

def main():
    errors = []
    for path in FILES:
        try:
            if not path.is_file():
                raise FileNotFoundError(path)
            inspect(path)
        except Exception as exc:
            errors.append(f"{path}: {exc}")
    if errors:
        for error in errors: print(f"ERROR: {error}", file=sys.stderr)
        return 1
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
