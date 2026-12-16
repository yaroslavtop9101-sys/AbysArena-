# Combat iteration 5 — gadget charges and hero-archetype effects

## Implemented in source
- Replaced the shared defensive pulse with gadget effects selected from each hero's existing combat `SuperType` archetype.
- Added two gadget activations per match for every fighter.
- Gadget charges are consumed on activation and shown in the combat HUD (`GADGET CHARGES: x / 2`).
- A new match restores both charges. A respawn within the same match does not restore spent charges.
- Gadget effects now include team healing/regeneration, team shields, dash/brief protection, stealth repositioning, haste/ammo recovery, drain/protection, enemy slow with a blast, aimed blast damage, radial projectiles, and a short damage boost.
- Existing Android GADGET touch target and desktop Left Shift input are retained.
- Fixed two accidental literal `\\n` sequences in `main.cpp` that had been left in source as text rather than actual line breaks.

## Important scope limits
- This is an archetype-based first pass, not 33 individually authored gadget kits.
- There are not yet two selectable gadget options per hero.
- Star Powers (two selectable passive options per hero) are not implemented in this iteration.
- Gadget effects are client-side prototypes; online server-authoritative validation is not implemented.
- Values need gameplay balancing and device testing.

## Verification
- ZIP integrity checked after packaging.
- Source-level checks confirm the charge field, match reset, activation gate, HUD counter, and touch/keyboard input remain present.
- No Android APK or Windows executable was built in this environment. A full compile/run test still requires the Raylib dependency and the appropriate Android SDK/NDK or Windows build toolchain.
