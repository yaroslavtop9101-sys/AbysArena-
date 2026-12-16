# Android build integration — iteration 3

## Added
- Android Gradle application module (`android/app`).
- NativeActivity manifest, landscape orientation, internet/network-state permissions.
- Android Gradle Plugin 8.7.3, compile SDK 35, min SDK 23.
- arm64-v8a ABI configuration.
- CMake Android shared-library target and Android system-library links.
- Existing C++ game source is now the native game target.

## Build prerequisites
Android Studio, Android SDK Platform 35, Android NDK, CMake 3.22.1, JDK 17, and network access for Gradle dependencies and Raylib 5.0.

## Build
Open the `android/` directory in Android Studio, sync Gradle, then choose **Build > Build Bundle(s) / APK(s) > Build APK(s)**.

Expected output: `android/app/build/outputs/apk/debug/app-debug.apk`.

## Validation status
This environment has no Android SDK/NDK or Gradle executable and cannot fetch Raylib from GitHub. An APK has NOT been built or device-tested here. This is Android project wiring, not a verified installable build. The first Android Studio build may expose integration issues requiring fixes against the installed NDK/Raylib toolchain.

## Remaining work
- Verify Raylib 5.0 Android backend against this NativeActivity/Gradle setup.
- Add Android-safe storage paths for profile/settings.
- Add lifecycle pause/resume and audio-focus handling.
- Add adaptive launcher icons and bundled Cyrillic font assets.
- Test touch input on real devices and aspect ratios.
- Implement all agreed gameplay systems and authoritative online PvP; current bots are not real PvP.
