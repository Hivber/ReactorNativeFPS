# Rendering effects integration status

## Active renderer

The unified gameplay path is `FilamentGameView.java` using Filament 1.75.0 / OpenGL. The older GLES terrain path in `landscape.cpp` is not the active unified gameplay renderer; `nativePrepareFilament` exports the terrain mesh and Filament imports it as a glTF asset. Rendering changes for the active game must therefore be made in the Filament view/material pipeline, not only in the retired GLES terrain shader.

## Implemented in this pass

- Replaced AgX tone mapping with Filament's native ACES tone mapper.
- Switched the active ambient occlusion configuration to GTAO, with bent normals, medium sampling quality, and high-quality filtering/upsampling.
- Enabled Filament PCSS soft-shadow mode and bounded penumbra search parameters; the directional sun now uses a 1.1-degree angular radius.
- Enabled Filament height fog with IBL-derived fog tint and restrained distance/height falloff.
- Preserved the existing terrain PBR input path: base color, tangent-space normal, ARM metallic/roughness/occlusion data, plus procedural vertex-color variation generated during terrain GLB construction.
- Preserved existing HDRI IBL, bloom, and the transient muzzle point light. These already provide environment lighting, emissive bloom support, and a localized weapon flash; this pass did not claim a general-purpose emissive bounce system.

Code commit: `dfdc0ffd8a923da4712f4ff1a1edc452ecab7b50`.

## Not yet implemented / requires a separate render feature

- True volumetric ray-marched fog: Filament's current `View.FogOptions` integration is height/distance fog with in-scattering, not full volumetric lighting.
- Subsurface scattering for foliage: requires a suitable subsurface material and explicit material assignment to the relevant vegetation renderables; it is not enabled by GTAO or the current glTF material path.
- Planar water reflections: no water surface geometry/material or reflection render target exists in the current scene. Screen-space reflections are not equivalent to planar reflections.
- Underwater caustics: no water volume/surface or underwater camera state exists to drive this effect.
- Fresnel water rim: requires a water material and surface normal/view-angle shader.
- General emissive bounce: bloom and the weapon muzzle point light exist, but there is no scene-wide emissive light propagation.

## Validation status

The code was committed to `stable/reactor-nativefps-baseline`. The GitHub Actions workflow-runs query for this commit returned zero runs at the time of this record. No successful Android build, shader runtime validation, performance measurement, or physical-device visual verification is claimed. PCSS/GTAO/fog need build and device validation before being treated as production-ready.
