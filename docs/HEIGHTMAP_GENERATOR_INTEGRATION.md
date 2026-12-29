# Heightmap Level Generator Integration

## Selected upstream tool

- Project: https://github.com/m-w-marker/heightmap-level-generator
- License: MIT. Exported maps and meshes may be used commercially.
- Runtime: browser WebGPU application; the upstream README documents desktop Chrome/Edge-class WebGPU as the expected environment.
- It is an authoring/export tool, not a native Android runtime dependency.

## Integration contract for ReactorNativeFPS

The generator is used to author terrain samples and world-layout data. It must not replace the game's runtime world system or become a required runtime dependency.

Preferred inputs:
- 16-bit grayscale heightmap PNG (or raw .r16) plus the matching metadata JSON.
- Splatmap and masks (road, town, water, slope, normal, curvature, flow) when exported.
- Layout JSON only for natural features (rivers, lakes, coastlines) and optional sparse wilderness trails/ruins if explicitly authored. No towns, cities, settlement grids or urban road networks.
- Do not import the generated GLB as a runtime asset while imported GLB loading is paused.

Data conventions documented upstream:
- 1 unit = 1 metre; map origin is at the map centre.
- X follows image columns; Z follows image rows; world axes are right-handed, Y-up.
- Metadata provides map size, maxH, pixel convention, masks and generation settings.
- 16-bit height values decode as height = value / 65535 * maxH. The import implementation must also account for the metadata's vertical base/offset and row-order convention rather than assuming every export uses the same origin.
- Mask images are linear data, not sRGB. Splatmap channels in the upstream default: R road, G rock, B water/shore, A grass. For this game, do not author urban roads; repurpose the red channel only if the import metadata explicitly defines a wilderness trail/ruin mask, otherwise ignore it.

## Required engine integration

1. Add a validated heightmap source that owns a bounded 16-bit sample grid and metadata.
2. Use one canonical sampling function (bilinear height sampling with explicit world-to-grid transform) for terrain mesh vertices, player ground queries, building placement, vegetation placement, animal navigation and Jolt collision.
3. Preserve deterministic world Seed behavior. A saved world must retain the heightmap asset/version/hash and generator version; never silently switch terrain for an existing save.
4. Feed masks/layout into material blending and placement exclusions: no vegetation/buildings on water; natural rivers/lakes/coastlines use their masks/layout; slope/curvature can constrain placement.
5. Keep the existing procedural generator as the deterministic fallback and future streamed-world source. Do not claim infinite streaming is complete until chunk streaming, LOD, physics partitioning and persistence are implemented.
6. Keep GLB import disabled. Do not add the generator's GLB export to the runtime path.

## Current verified baseline (2026-12-29)

- `world_terrain_generator.cpp/.h` is compiled into `reactor_native`, but it currently provides a seeded FastNoiseLite height sampler and is not wired into `landscape.cpp`.
- `landscape.cpp` still generates a fixed 129 x 129 mesh over -100..100 metres using its legacy `terrain()` function.
- `landscapeHeight()` and `landscapeCopyCollisionHeights()` sample that legacy surface; Filament receives the mesh through the existing Java terrain migration path.
- The Heightmap Level Generator has not yet been run for this repository and no exported heightmap, metadata, masks or layout are present in the current branch.
- Therefore no generated map has been applied yet. Do not report the generator as integrated until an exported map has been imported and render/collision/gameplay height queries share it.

## Acceptance tests

- Reject missing, truncated, wrong-dimension, unsupported-bit-depth and inconsistent metadata inputs.
- Verify known sample points, vertical range, row orientation and world bounds.
- Verify adjacent mesh triangles, player ground queries and collision height samples agree within the documented interpolation tolerance.
- Verify same source + same seed yields identical terrain and placement masks.
- Verify save/load refuses a missing or changed terrain source hash instead of silently changing world geometry.
- Verify fallback to procedural terrain when no authored heightmap is selected.
