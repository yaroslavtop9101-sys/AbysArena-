# ABYSS ARENA — prototype + approved production specification

Android-first 2D top-down hero arena project. This archive contains the original C++17/raylib prototype, a first persistent settings-menu upgrade, the approved master game specification and the generated icon concept.

## Current prototype
- C++17 + raylib 5 (fetched by CMake at configure time)
- Existing local prototype: 33 legacy fighters, three bot-based modes, local profile save, shop/cases/pass, basic friends/chat client
- Added settings screen with persistent preferences: language selection, graphics preset, FPS selection, UI scale, movement/aim sensitivity, vibration preference, interface/accessibility toggles, privacy and notification preferences
- Added Android multi-touch combat input: left movement stick, right aim/fire stick and dedicated Super button; desktop keyboard/mouse input remains available
- `ABYSS_ARENA_MASTER_SPEC.md` contains the agreed target design, systems and release criteria
- `assets/abyss_arena_icon_concept.png` is the current icon artwork concept (no title lettering embedded)

## Build desktop prototype
Requires CMake, C++17 compiler, platform graphics dependencies and network access on first configure because CMake FetchContent downloads raylib 5.0.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Important status — Android
This is **not yet an installable Android APK/AAB**. Multi-touch combat controls are now implemented in the game loop, but the source still uses a desktop entry point. Android native-app-glue/Gradle packaging, Cyrillic font assets, safe-area scaling and actual-device QA remain required. See `android/ANDROID_PORT_STATUS.md`.

## Important status — online
The current match simulation is local against bots. The small Python service supports basic friends/chat only and is not a secure production backend. It must not be exposed publicly without authentication, encryption, moderation, rate limits and operational hardening. Real-time PvP requires an authoritative match server.

## Product specification
Read `ABYSS_ARENA_MASTER_SPEC.md` before implementing additional systems. It distinguishes the agreed target from legacy prototype features and lists acceptance criteria.


## Android project
An initial Gradle/CMake Android application scaffold is in `android/`. See `android/ANDROID_BUILD_GUIDE.md`. No APK is included because this build environment has no Android SDK/NDK or Gradle.
\n## Combat iteration 4\n- Added a playable defensive gadget prototype: 12-second cooldown, brief self-shield, 8% self-heal, and a shorter shield for nearby teammates.\n- Android touch button: GADGET. Desktop test key: Left Shift. Super remains separate.\n- This is a shared prototype gadget; individual hero gadgets, star powers, limited match charges and HUD cooldowns are still outstanding.\n