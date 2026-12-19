#!/usr/bin/env python3
"""Inspect approved tree GLB files without modifying or downloading any assets."""
import json
import pathlib
import struct
import sys

FILES = [
    pathlib.Path("app/src/main/assets/models/forest_tree_00.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_01.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_02.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_03.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_04.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_05.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_06.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_07.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_08.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_09.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_10.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_11.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_12.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_13.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_14.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_15.glb"),
    pathlib.Path("app/src/main/assets/models/forest_tree_16.glb"),
]

def read_glb(path):
    data = path.read_bytes()
    if len(data) < 20 or data[:4] != b"glTF":
        raise ValueError(f"{path}: invalid GLB header")
    version, declared_length = struct.unpack_from("<II", data, 4)
    if version != 2 or declared_length != len(data):
        raise ValueError(f"{path}: invalid GLB v{version} length")
    offset = 12
    document = None
    binary = b""
    while offset + 8 <= len(data):
        length, kind = struct.unpack_from("<II", data, offset)
        offset += 8
        chunk = data[offset:offset + length]
        if len(chunk) != length:
            raise ValueError(f"{path}: truncated GLB chunk")
        if kind == 0x4E4F534A:
            document = json.loads(chunk.rstrip(b" \t\r\n\0").decode("utf-8"))
        elif kind == 0x004E4942:
            binary = chunk
        offset += length
    if document is None:
        raise ValueError(f"{path}: missing JSON chunk")
    return document, binary

def image_dimensions(payload):
    if payload.startswith(b"\x89PNG\r\n\x1a\n") and len(payload) >= 24:
        return struct.unpack_from(">II", payload, 16)
    if payload.startswith(b"\xff\xd8"):
        i = 2
        while i + 4 <= len(payload):
            if payload[i] != 0xFF:
                i += 1
                continue
            marker = payload[i + 1]
            i += 2
            if marker in (0xD8, 0xD9) or 0xD0 <= marker <= 0xD7:
                continue
            if i + 2 > len(payload):
                break
            size = int.from_bytes(payload[i:i + 2], "big")
            if size < 2 or i + size > len(payload):
                break
            if marker in (0xC0, 0xC1, 0xC2, 0xC3, 0xC5, 0xC6, 0xC7, 0xC9, 0xCA, 0xCB, 0xCD, 0xCE, 0xCF):
                return (int.from_bytes(payload[i + 3:i + 5], "big"),
                        int.from_bytes(payload[i + 5:i + 7], "big"))
            i += size
    return None

def inspect(path):
    doc, binary = read_glb(path)
    accessors = doc.get("accessors", [])
    meshes = doc.get("meshes", [])
    positions = [a.get("count", 0) for a in accessors if a.get("type") == "VEC3"]
    indices = [a.get("count", 0) for a in accessors if a.get("type") == "SCALAR"]
    primitive_count = sum(len(m.get("primitives", [])) for m in meshes)
    triangle_count = 0
    alpha_primitive_counts = {}
    for mesh in meshes:
        for primitive in mesh.get("primitives", []):
            mode = primitive.get("mode", 4)
            if mode == 4:
                index_count = (accessors[primitive["indices"]].get("count", 0)
                               if "indices" in primitive else
                               accessors[primitive["attributes"]["POSITION"]].get("count", 0))
                triangle_count += index_count // 3
            material = doc.get("materials", [])[primitive.get("material", 0)]
            alpha_mode = material.get("alphaMode", "OPAQUE")
            alpha_primitive_counts[alpha_mode] = alpha_primitive_counts.get(alpha_mode, 0) + 1
    material_rows = []
    for index, material in enumerate(doc.get("materials", [])):
        pbr = material.get("pbrMetallicRoughness", {})
        slots = [key for key in ("baseColorTexture", "metallicRoughnessTexture", "normalTexture", "occlusionTexture", "emissiveTexture") if key in material or key in pbr]
        material_rows.append((index, material.get("alphaMode", "OPAQUE"),
                              bool(material.get("doubleSided", False)), ",".join(slots) or "none"))
    texture_rows = []
    views = doc.get("bufferViews", [])
    for index, image in enumerate(doc.get("images", [])):
        if "bufferView" in image:
            view = views[image["bufferView"]]
            start = view.get("byteOffset", 0)
            payload = binary[start:start + view["byteLength"]]
            dims = image_dimensions(payload)
            texture_rows.append((index, image.get("mimeType", "unknown"), dims, len(payload)))
        elif "uri" in image:
            texture_path = path.parent / image["uri"]
            payload = texture_path.read_bytes()
            dims = image_dimensions(payload)
            texture_rows.append((index, image.get("mimeType", "external"), dims, len(payload)))
        else:
            texture_rows.append((index, image.get("mimeType", "external"), None, 0))
    print(f"\n{path}: {path.stat().st_size:,} bytes")
    print(f"  meshes={len(meshes)} primitives={primitive_count} nodes={len(doc.get('nodes', []))}")
    print(f"  triangles={triangle_count:,}; alpha primitive counts={alpha_primitive_counts}")
    print(f"  POSITION accessor counts={positions}; SCALAR accessor counts={indices}")
    print(f"  materials={len(material_rows)}")
    for row in material_rows:
        print(f"    material[{row[0]}] alphaMode={row[1]} doubleSided={row[2]} textureSlots={row[3]}")
    print(f"  embedded images={len(texture_rows)}")
    for row in texture_rows:
        print(f"    image[{row[0]}] mime={row[1]} dimensions={row[2]} bytes={row[3]:,}")
    return doc

def main():
    failed = False
    for path in FILES:
        if not path.is_file():
            print(f"ERROR: required source tree asset missing: {path}", file=sys.stderr)
            failed = True
            continue
        try:
            inspect(path)
        except Exception as exc:
            print(f"ERROR: {path}: {exc}", file=sys.stderr)
            failed = True
    return 1 if failed else 0

if __name__ == "__main__":
    raise SystemExit(main())
