#!/usr/bin/env python3
"""Split the approved low-poly forest pack into standalone tree GLBs.

The source pack contains 13 atlas-backed background tree meshes, 9 rock meshes,
and four branch/trunk pairs. Rocks are deliberately excluded. All embedded
geometry and texture bufferViews required by each tree are copied and remapped.
"""
import argparse
import json
import os
import struct

def align4(data):
    return data + (b"\0" * ((-len(data)) & 3))

def build_tree(doc, binary, node_indices, output_path):
    meshes = doc.get("meshes", [])
    nodes = doc.get("nodes", [])
    selected_nodes = [nodes[i] for i in node_indices]
    mesh_ids = sorted({n["mesh"] for n in selected_nodes})
    accessor_ids = set()
    material_ids = set()
    for mid in mesh_ids:
        for prim in meshes[mid].get("primitives", []):
            accessor_ids.update(prim.get("attributes", {}).values())
            if "indices" in prim:
                accessor_ids.add(prim["indices"])
            for target in prim.get("targets", []):
                accessor_ids.update(target.values())
            if "material" in prim:
                material_ids.add(prim["material"])

    def texture_ids_from(obj):
        found = set()
        if isinstance(obj, dict):
            for key, value in obj.items():
                if key == "index" and isinstance(value, int):
                    found.add(value)
                else:
                    found.update(texture_ids_from(value))
        elif isinstance(obj, list):
            for value in obj:
                found.update(texture_ids_from(value))
        return found

    texture_ids = set()
    for mid in material_ids:
        texture_ids.update(texture_ids_from(doc["materials"][mid]))
    image_ids = set()
    sampler_ids = set()
    for tid in texture_ids:
        tex = doc["textures"][tid]
        if "source" in tex:
            image_ids.add(tex["source"])
        if "sampler" in tex:
            sampler_ids.add(tex["sampler"])

    component_sizes = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
    type_components = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4,
                       "MAT2": 4, "MAT3": 9, "MAT4": 16}
    new_binary = bytearray()
    new_views = []

    def append_view(old_view_id, relative_offset, byte_length):
        old_view = doc["bufferViews"][old_view_id]
        source_start = old_view.get("byteOffset", 0) + relative_offset
        payload = binary[source_start:source_start + byte_length]
        if len(payload) != byte_length:
            raise ValueError(f"truncated bufferView {old_view_id}")
        new_binary[:] = align4(bytes(new_binary))
        new_offset = len(new_binary)
        new_binary.extend(payload)
        view = dict(old_view)
        view["buffer"] = 0
        view["byteOffset"] = new_offset
        view["byteLength"] = byte_length
        new_views.append(view)
        return len(new_views) - 1

    accessor_map = {old: i for i, old in enumerate(sorted(accessor_ids))}
    material_map = {old: i for i, old in enumerate(sorted(material_ids))}
    texture_map = {old: i for i, old in enumerate(sorted(texture_ids))}
    image_map = {old: i for i, old in enumerate(sorted(image_ids))}
    sampler_map = {old: i for i, old in enumerate(sorted(sampler_ids))}
    mesh_map = {old: i for i, old in enumerate(mesh_ids)}

    new_accessors = []
    for old_id in sorted(accessor_ids):
        acc = dict(doc["accessors"][old_id])
        component_size = component_sizes[acc["componentType"]]
        element_size = component_size * type_components[acc["type"]]
        if "bufferView" in acc:
            old_view_id = acc["bufferView"]
            old_view = doc["bufferViews"][old_view_id]
            stride = old_view.get("byteStride", element_size)
            count = acc.get("count", 0)
            span = 0 if count == 0 else (count - 1) * stride + element_size
            acc["bufferView"] = append_view(old_view_id, acc.get("byteOffset", 0), span)
            acc["byteOffset"] = 0
        if "sparse" in acc:
            sparse = dict(acc["sparse"])
            sparse_count = sparse["count"]
            indices = dict(sparse["indices"])
            index_size = component_sizes[indices["componentType"]]
            indices["bufferView"] = append_view(
                indices["bufferView"], indices.get("byteOffset", 0), sparse_count * index_size)
            indices["byteOffset"] = 0
            values = dict(sparse["values"])
            values["bufferView"] = append_view(
                values["bufferView"], values.get("byteOffset", 0), sparse_count * element_size)
            values["byteOffset"] = 0
            sparse["indices"] = indices
            sparse["values"] = values
            acc["sparse"] = sparse
        new_accessors.append(acc)

    def remap_texture_refs(value):
        if isinstance(value, dict):
            out = {}
            for key, item in value.items():
                if key == "index" and isinstance(item, int):
                    out[key] = texture_map[item]
                else:
                    out[key] = remap_texture_refs(item)
            return out
        if isinstance(value, list):
            return [remap_texture_refs(x) for x in value]
        return value

    new_materials = [remap_texture_refs(dict(doc["materials"][i])) for i in sorted(material_ids)]
    new_textures = []
    for old_id in sorted(texture_ids):
        tex = dict(doc["textures"][old_id])
        if "source" in tex: tex["source"] = image_map[tex["source"]]
        if "sampler" in tex: tex["sampler"] = sampler_map[tex["sampler"]]
        new_textures.append(tex)
    new_images = []
    texture_dir = os.path.join(os.path.dirname(output_path), "forest_textures")
    os.makedirs(texture_dir, exist_ok=True)
    for old_id in sorted(image_ids):
        image = doc["images"][old_id]
        if "bufferView" not in image:
            raise ValueError(f"image {old_id} is not embedded in a GLB bufferView")
        view = doc["bufferViews"][image["bufferView"]]
        start = view.get("byteOffset", 0)
        payload = binary[start:start + view["byteLength"]]
        texture_name = f"forest_image_{old_id:02d}.png"
        texture_path = os.path.join(texture_dir, texture_name)
        if not os.path.exists(texture_path):
            with open(texture_path, "wb") as texture_file:
                texture_file.write(payload)
        new_images.append({"uri": f"forest_textures/{texture_name}", "mimeType": image.get("mimeType", "image/png")})
    new_meshes = []
    for old_id in mesh_ids:
        mesh = dict(meshes[old_id])
        primitives = []
        for old_prim in mesh.get("primitives", []):
            prim = dict(old_prim)
            prim["attributes"] = {k: accessor_map[v] for k, v in prim.get("attributes", {}).items()}
            if "indices" in prim: prim["indices"] = accessor_map[prim["indices"]]
            if "material" in prim: prim["material"] = material_map[prim["material"]]
            if "targets" in prim:
                prim["targets"] = [{k: accessor_map[v] for k, v in target.items()} for target in prim["targets"]]
            primitives.append(prim)
        mesh["primitives"] = primitives
        new_meshes.append(mesh)

    new_nodes = []
    for old in selected_nodes:
        node = dict(old)
        node["mesh"] = mesh_map[node["mesh"]]
        node.pop("children", None)
        new_nodes.append(node)

    result = {
        "asset": dict(doc["asset"]),
        "scene": 0,
        "scenes": [{"name": os.path.basename(output_path), "nodes": list(range(len(new_nodes)))}],
        "nodes": new_nodes,
        "meshes": new_meshes,
        "accessors": new_accessors,
        "bufferViews": new_views,
        "buffers": [{"byteLength": len(new_binary)}],
        "materials": new_materials,
        "textures": new_textures,
        "images": new_images,
        "samplers": [doc["samplers"][i] for i in sorted(sampler_ids)],
    }
    for key in ("extensionsUsed", "extensionsRequired"):
        if key in doc: result[key] = doc[key]
    json_bytes = json.dumps(result, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    json_bytes += b" " * ((-len(json_bytes)) & 3)
    bin_bytes = align4(bytes(new_binary))
    total = 12 + 8 + len(json_bytes) + 8 + len(bin_bytes)
    with open(output_path, "wb") as f:
        f.write(struct.pack("<4sII", b"glTF", 2, total))
        f.write(struct.pack("<I4s", len(json_bytes), b"JSON")); f.write(json_bytes)
        f.write(struct.pack("<I4s", len(bin_bytes), b"BIN\0")); f.write(bin_bytes)
    return len(new_binary)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--input", required=True)
    ap.add_argument("--output-dir", required=True)
    args = ap.parse_args()
    raw = open(args.input, "rb").read()
    if raw[:4] != b"glTF" or struct.unpack_from("<I", raw, 4)[0] != 2:
        raise SystemExit("Input is not a GLB 2.0 file")
    total = struct.unpack_from("<I", raw, 8)[0]
    pos = 12
    doc = None
    binary = b""
    while pos < total:
        length, kind = struct.unpack_from("<I4s", raw, pos); pos += 8
        chunk = raw[pos:pos + length]; pos += length
        if kind == b"JSON": doc = json.loads(chunk.decode("utf-8").rstrip(" \\t\\r\\n\0"))
        elif kind == b"BIN\0": binary = chunk
    if doc is None or not binary:
        raise SystemExit("GLB JSON or BIN chunk missing")
    os.makedirs(args.output_dir, exist_ok=True)
    specs = []
    # 13 independent background tree meshes; rock meshes 13..21 are excluded.
    for i, node_id in enumerate(range(4, 29, 2)):
        specs.append((f"forest_tree_{i:02d}.glb", [node_id]))
    # Four complete foreground trees, each assembled from its matching branch and trunk.
    for i, (branch, trunk) in enumerate(((48,56),(50,58),(52,60),(54,62)), start=13):
        specs.append((f"forest_tree_{i:02d}.glb", [branch, trunk]))
    total_bytes = 0
    for filename, node_ids in specs:
        path = os.path.join(args.output_dir, filename)
        size = build_tree(doc, binary, node_ids, path)
        total_bytes += os.path.getsize(path)
        print(f"created {path}: {os.path.getsize(path)} bytes, BIN={size}")
    if len(specs) != 17:
        raise SystemExit("Expected 17 split tree assets")
    print(f"Split {len(specs)} trees; total output={total_bytes} bytes")

if __name__ == "__main__":
    main()
