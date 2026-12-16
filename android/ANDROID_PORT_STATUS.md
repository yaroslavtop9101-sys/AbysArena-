# Android port status — Abyss Arena

## Implemented in this iteration
- Landscape-first combat HUD layout (1280x720 logical canvas).
- Multi-touch input layer using raylib touch APIs.
- Left virtual stick for movement; movement sensitivity uses the saved settings value.
- Right virtual stick for aiming; dragging it fires continuously while ammunition and cooldown permit.
- Dedicated Super touch button; it activates only when the Super meter is full.
- Keyboard/mouse input remains available for desktop development and regression testing.
- Touch overlay is drawn only during an active match, not over menus or result screens.

## Not yet an installable Android package
The current source still uses a desktop `main()` entry point and desktop CMake target. Android packaging needs the raylib Android native-app-glue entry point, Android Gradle project, SDK/NDK configuration, app icon/adaptive icon resources, permission review, and physical-device testing. This archive intentionally does not claim to contain a working APK.

## Android release requirements
1. Use a raylib Android template matching the pinned raylib version and move the game loop behind its Android entry point.
2. Build arm64-v8a first; add armeabi-v7a only if device coverage requires it.
3. Set landscape orientation and keep-screen-on only while in a match.
4. Add bundled Cyrillic-capable fonts and four complete locale catalogs.
5. Add safe-area handling for cutouts and gesture/navigation bars; scale the logical 1280x720 UI to the actual display.
6. Test at least 16:9, 20:9, tablet, 60 Hz and high-refresh devices.
7. Test simultaneous movement + aim/fire + Super touch, interrupted touches, app pause/resume, low-memory recovery and audio focus.
8. Produce signed release APK/AAB only after local SDK/NDK build and device QA.

## Known gameplay gaps
- The existing local match simulation is still bot-based, not authoritative online PvP.
- Gadget support, all eight agreed modes, complete roster conversion, production account services, moderation and server-authoritative progression remain future implementation work.
