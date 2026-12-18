# CI trigger for the CC0 weapon asset upgrade

This commit intentionally exercises the updated Android push workflow after the asset-fetch step and GLB metallic / roughness shader changes were added.

The workflow must:
1. Fetch the Assault Carbine and Service Pistol GLB files from their pinned CC0 CDN URLs.
2. Validate the downloaded GLB 2.0 headers and expected file sizes.
3. Compile the Android ARM64 native library and package the APK.
4. Verify that both weapon GLBs are present in the resulting APK archive.

A successful build confirms compilation and packaging only. Device-side rendering validation remains a separate required check.
