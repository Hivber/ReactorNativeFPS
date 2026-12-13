# ReactorNativeFPS

Native Android first-person shooter prototype set inside a nuclear power plant.

## Technology

- Android native Activity + `GLSurfaceView`
- C++17 gameplay/rendering layer
- OpenGL ES 3.0
- JNI bridge between Java and C++
- Initial target ABI: `arm64-v8a`

## Project status

Repository initialized. The initial prototype source package is being integrated and the Android/NDK CI build is not yet verified. Do not treat this repository as a release APK until a GitHub Actions build succeeds and the APK is smoke-tested on a device.

## Planned build flow

GitHub Actions will build the Android APK using the Android SDK/NDK. Termux will be used for downloading, installing, and testing CI artifacts on an ARM64 Android device.

## Gameplay direction

A fully native 3D first-person experience in an industrial nuclear power plant environment, with procedural geometry and textures, first-person movement, and hostile training drones. This is an original fictional game environment, not a simulation of operating a real nuclear facility.
