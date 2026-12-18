# Asset-enabled Android build verification

The Android workflow now fetches the two pinned CC0 weapon GLBs before invoking Gradle. Its verification stage checks that both GLB files are present in the APK archive in addition to the existing APK metadata check.

A successful CI build verifies packaging and native compilation. It does not replace on-device visual QA: weapon orientation, scale, material response, frame time, and fallback behavior must still be checked on an ARM64 Android device.
