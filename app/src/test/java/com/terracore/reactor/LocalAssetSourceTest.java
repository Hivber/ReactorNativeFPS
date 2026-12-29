package com.terracore.reactor;
import org.junit.Test;
import static org.junit.Assert.*;
public final class LocalAssetSourceTest {
 @Test public void rejectsTraversalAndAbsolutePaths() {
  assertFalse(LocalAssetSource.isSafeRelativePath("../secret"));
  assertFalse(LocalAssetSource.isSafeRelativePath("models/../../secret"));
  assertFalse(LocalAssetSource.isSafeRelativePath("/models/tree.glb"));
  assertFalse(LocalAssetSource.isSafeRelativePath("models\\tree.glb"));
  assertFalse(LocalAssetSource.isSafeRelativePath("models//tree.glb"));
 }
 @Test public void modelLoadingAndDownloadsAreDisabled() {
  assertFalse(LocalAssetSource.ENABLE_MODEL_ASSET_LOADING);
  assertTrue(LocalAssetSource.isModelAssetPath("models/ak47.glb"));
  assertFalse(LocalAssetSource.isModelAssetReadAllowed("models/ak47.glb"));
  assertFalse(LocalAssetSource.isModelAssetReadAllowed("models/vegetation/quiver_tree/quiver_tree_02.bin"));
  assertFalse(LocalAssetSource.isModelAssetReadAllowed("environment/props/barrel.glb"));
  assertTrue(LocalAssetSource.isModelAssetReadAllowed("environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png"));
  assertTrue(LocalAssetSource.isModelAssetReadAllowed("textures/building/stone/stone_basecolor.png"));
  assertTrue(LocalAssetSource.isModelAssetPath("models/vegetation/quiver_tree/quiver_tree_02.bin"));
  assertTrue(LocalAssetSource.isModelAssetPath("environment/props/barrel.glb"));
  assertFalse(LocalAssetSource.isModelAssetPath("environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png"));
  assertFalse(LocalAssetSource.isModelAssetPath("textures/building/stone/stone_basecolor.png"));
 }
 @Test public void recognizesExternalRuntimeAssets() {
  assertTrue(LocalAssetSource.isSafeRelativePath("models/vegetation/coconut_palm/coconut_palm.glb"));
  assertTrue(LocalAssetSource.isExternalAssetPath("models/stone.glb"));
  assertTrue(LocalAssetSource.isExternalAssetPath("environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png"));
  assertTrue(LocalAssetSource.isExternalAssetPath("models/ak47.glb"));
  assertTrue(LocalAssetSource.isExternalAssetPath("models/stone_axe.glb"));
  assertTrue(LocalAssetSource.isExternalAssetPath("models/stone_pickaxe.glb"));
  assertFalse(LocalAssetSource.isExternalAssetPath("filament/ibl/ibl_ibl.ktx"));
  assertFalse(LocalAssetSource.isExternalAssetPath("hdri/source.hdr"));
  assertFalse(LocalAssetSource.isExternalAssetPath("audio/gunshot.wav"));
  assertTrue(LocalAssetSource.isExternalAssetPath("textures/building/stone/stone_basecolor.png"));
  assertFalse(LocalAssetSource.isExternalAssetPath("vfx/kenney/muzzle_01.png"));
 }
 @Test public void rejectsNonRuntimeNamespaces() {
  assertFalse(LocalAssetSource.isExternalAssetPath("licenses/Jolt-MIT.txt"));
  assertFalse(LocalAssetSource.isExternalAssetPath("private/secret.bin"));
 }
}
