package com.terracore.reactor;
import org.junit.Test;
import static org.junit.Assert.*;
public final class LocalAssetSourceTest {
 @Test public void rejectsTraversalAndAbsolutePaths() {
  assertFalse(LocalAssetSource.isSafeRelativePath("../secret"));
  assertFalse(LocalAssetSource.isSafeRelativePath("models/../../secret"));
  assertFalse(LocalAssetSource.isSafeRelativePath("/models/tree.glb"));
  assertFalse(LocalAssetSource.isSafeRelativePath("models\\\\tree.glb"));
  assertFalse(LocalAssetSource.isSafeRelativePath("models//tree.glb"));
 }
 @Test public void recognizesExternalRuntimeAssets() {
  assertTrue(LocalAssetSource.isSafeRelativePath("models/vegetation/coconut_palm/coconut_palm.glb"));
  assertTrue(LocalAssetSource.isExternalAssetPath("models/stone.glb"));
  assertTrue(LocalAssetSource.isExternalAssetPath("environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png"));
 }
 @Test public void keepsGeneratedFilamentAssetsPackaged() {
  assertFalse(LocalAssetSource.isExternalAssetPath("filament/ibl/ibl_ibl.ktx"));
  assertFalse(LocalAssetSource.isExternalAssetPath("filament/materials/stone_building.filamat"));
  assertFalse(LocalAssetSource.isExternalAssetPath("audio/gunshot.wav"));
 }
}
