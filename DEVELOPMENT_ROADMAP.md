# Abyss Arena — development roadmap

## Iteration 1 — project foundation
- Preserve the existing C++17/raylib prototype.
- Add persistent settings and master game specification.

## Iteration 2 — Android combat input (this update)
- Add multi-touch movement and aiming sticks.
- Add continuous touch firing and a dedicated Super button.
- Keep desktop keyboard/mouse controls for development.
- Document Android packaging blockers and QA requirements.

## Iteration 3 — Android application shell
- Adopt the raylib Android native-app-glue template pinned to the same raylib release.
- Add Gradle/SDK/NDK configuration, landscape manifest, adaptive icon and resource packaging.
- Add logical-screen scaling, safe areas and lifecycle handling.
- Build and test arm64-v8a APK on real devices.

## Iteration 4 — combat completeness
- Implement gadget charges, star powers, level progression and full character-specific abilities.
- Convert all agreed fighters and validate each ability in the training arena.
- Add remaining maps, destructible objects and match rules.

## Iteration 5 — game modes and progression
- Implement all eight agreed modes, PvE bosses, quests, events and season structure.
- Implement the 200-step trophy road through 40,000 cups and prestige milestones.
- Validate reward economy and prevent duplicate/invalid claims.

## Iteration 6 — online services
- Replace bot-only PvP with an authoritative match server.
- Add secure authentication, matchmaking, reconnect, server-side combat validation and persistence.
- Harden friends, Orders, chat, moderation, privacy and reporting.

## Iteration 7 — content and release
- Complete four locales, audio, animations, effects, accessibility and settings behavior.
- Add telemetry with privacy safeguards, crash reporting and QA matrices.
- Produce signed APK/AAB and a separately tested Windows build.

A feature is complete only when it works in a testable build; a menu label or design document alone does not count as implementation.
