# ABYSS ARENA — MASTER GAME DESIGN & IMPLEMENTATION SPECIFICATION

**Target:** Android first (phones and tablets), portrait-independent landscape gameplay.  
**Secondary target:** Windows development/test build.  
**Genre:** 2D top-down hero arena, real-time PvP/PvE.  
**Visual direction:** dark fantasy, celestial gold, abyssal crimson, mythological architecture.  
**Status:** this is the agreed product specification and implementation target. It is not a claim that every listed online service is already implemented in the current prototype.

---

## 1. Product principles

1. Abyss Arena is an original game, not a direct copy of Brawl Stars. It may share broad genre conventions (top-down arena, teams, short matches), but must have its own world, interface, maps, characters, animation language, sound identity, progression and economy.
2. Android is the primary platform. All gameplay controls must work by touch; mouse/keyboard are development conveniences for Windows.
3. Every visible control must have a real action. Do not ship decorative buttons, fake matchmaking, fake online status, fake server authority or fake rewards.
4. Online PvP must be server-authoritative. Clients may predict movement and interpolate remote players, but the server validates movement, attacks, hit results, cooldowns, health, deaths, match outcomes, rating and rewards.
5. All fighters and gameplay-affecting abilities are earnable through play. No pay-to-win upgrades. Monetization, if ever introduced, is direct cosmetic purchase with clear prices; no real-money random loot boxes.
6. The game must be content-rich without sacrificing stability. Device quality presets, asset streaming, texture compression, memory budgets and optional downloads are required. A large install size is acceptable only when the content justifies it; size alone is not a quality target.
7. Religion and mythology are treated respectfully. Character biographies and powers are original fictional interpretations and must not be presented as authoritative scripture.
8. Save data must be versioned, validated and recoverable. Account progress must ultimately be stored server-side for online play.

## 2. World, factions and lore

The world is a contested arena between divine, infernal and mythological powers. Factions are narrative identity only; faction does not determine team assignment or combat strength.

### Initial factions
- **Heavens:** Michael, Gabriel, Raphael.
- **Inferno:** Lucifer, Lilith, Beelzebub.
- **Fallen:** Judas, Cain, Azazel.
- **Olympus:** Zeus, Hades, Poseidon.
- **Egyptian pantheon:** Ra, Anubis, Isis.
- **Eden / Chosen / other origins:** Adam, Eve, Moses, Mary and other lore-linked fighters.

Future content may introduce Mesopotamian/Babylonian, Slavic and Japanese deities, Titans and mythological monsters.

### Lore systems
- Each fighter has a biography, origin, faction, personality, relationships, voice lines, introduction, victory pose and collection entry.
- Seasonal story is released in chapters with illustrated scenes, short dialogue and playable objectives.
- The Pantheon collection/encyclopedia contains biographies, faction notes, relationships, voice-line gallery and unlock history.
- Do not invent quotations and attribute them to religious source texts. Label original lore as Abyss Arena fiction.

## 3. Combat roles (classes)

Class is a combat role, never a rarity tier. A fighter has one primary class; hybrid mechanics may exist without changing the primary class.
1. **Tank:** high survivability, frontline space control.
2. **Fighter:** balanced sustained damage and durability.
3. **Assassin:** mobility and burst, vulnerable when caught.
4. **Sniper:** long range and precision, weaker at close range.
5. **Support:** healing, shields, buffs and team utility.
6. **Controller:** area denial, slows, walls and objective control.
7. **Artillery:** indirect/area attacks, pressure behind cover.

Separate progression axes: faction, class, fighter level, fighter mastery and cosmetic collection. Do not use Common/Rare/Epic/Mythic/Legendary fighter rarity as the core roster progression model.

## 4. Initial roster and signature concepts

The agreed initial launch target is 33 fighters. The original archive contains a different 33-character roster and must be reconciled against this approved roster before content lock. Core named fighters and signature concepts:

- **Michael:** every third sword hit becomes heated; Super: battle cry grants allied shields.
- **Lucifer:** damage rises as health falls; Super: falling star leaves a damaging fire zone.
- **Judas:** attacks collect silver coins; Super: swaps positions with a marked enemy.
- **Lilith:** marks enemies; attacks against marked targets deal critical damage.
- **Mary:** does not use a conventional projectile; deploys a protective dome for allies.
- **Moses:** manipulates water, creating walls and temporary passages.
- **Adam:** Eden-origin Fighter; blade combo; Super “Primal Force” temporarily empowers attacks and resistance; gadget “Eden Guard” grants a shield; passive restores a small amount of health after a completed attack chain.
- **Gabriel:** celestial herald; long-range identity and a distinct trumpet/sound-wave ultimate.
- **Leviathan:** large sea-monster controller/tank concept with water pressure and arena control.
- **Abaddon:** destructive abyssal fighter with area pressure.
- **Zeus:** thunder-based damage and storm effects.
- **Anubis:** underworld judge with marks/judgement mechanics.

Remaining roster slots are to be completed from the approved character list in the project backlog. Each fighter definition must include: stable ID, display name, epithet, faction, class, base health, movement speed, attack type, attack damage, range, reload/cooldown, projectile behavior, Super, two gadgets, two Star Powers, level scaling, mastery track, voice set, animation set, icon, model/sprite assets and localization keys.

### Fighter abilities
- Main attack: explicit range, damage, reload, projectile speed, spread, collision radius, piercing/area behavior and server validation.
- Super: charged through combat/objectives; clear charge UI, activation feedback and cooldown/state rules.
- Gadgets: two selectable per fighter, limited charges per match.
- Star Powers: two selectable passive/tactical choices.
- Higher fighter levels (1–11) provide moderate stat progression; no runaway stat gaps.
- Late progression may offer two equal-power tactical specializations.
- Mastery unlocks titles, frames, emotes, cosmetics and profile recognition, not paid combat power.

## 5. Match modes

Initial target modes:
1. **Showdown:** 8-player free-for-all. Survival placement determines trophy change; map danger zone closes according to a server-controlled schedule.
2. **Knockout:** 3v3 elimination rounds. Team wins the match by taking the required rounds. Clear round transition, spectator/death state and anti-stalling rules.
3. **Vault Heist:** 3v3 objective mode. Teams attack the opposing vault while defending their own. Server validates vault damage and match timer.
4. **Divine Conquest:** 3v3 capture-and-control of three points. Score accrues while controlling objectives.
5. **Relic Hunt:** 3v3 collect and deliver relics/artifacts to the team's deposit point. Carriers have readable status and drop rules.
6. **Infernal Siege:** three-player cooperative PvE against escalating enemy waves. Boss waves, team revive rules and resource rewards.
7. **Apocalypse:** three-player PvE boss encounter with phases, telegraphed attacks, arena hazards and team roles.
8. **Dominion:** 3v3 control of multiple territories; territory ownership and scoring are server-authoritative.

### PvE bosses
Leviathan, Beast of Babylon, Kronos, Abaddon and Typhon. Each boss requires multiple phases, unique telegraphs, arena mechanics, music cues, difficulty tiers and reward tables. Boss behavior must be deterministic enough for fair play and server simulation.

### Training arena
- Damage test dummies and damage statistics.
- Test attack range, projectile behavior, Super, gadgets and Star Powers.
- Switch fighters and builds without spending resources.
- Practice with friends in a private room.
- No trophy loss or rating change.

## 6. Android controls and match HUD

Landscape touch layout:
- Left virtual joystick: movement, with configurable dead zone and sensitivity.
- Right virtual joystick: aim; releasing/confirming triggers the selected attack according to the chosen control scheme.
- Dedicated Super button, gadget button, emote button and contextual objective interaction.
- Optional assisted targeting and auto-aim are accessibility/control options, never hidden advantages in competitive matchmaking.
- Touch targets must be large enough for phones and tablets. Respect safe areas, display cutouts and different aspect ratios.
- Settings include button size, opacity, position, sensitivity, left/right-handed layout and saved HUD presets.
- Haptic feedback is optional and can be disabled.
- The HUD displays health, ammo/reload, Super charge, gadget charges, match timer, objective progress, teammate status and readable hit feedback.
- Damage numbers, health bars, status indicators, hints and minimap visibility are configurable.

## 7. Main menu and navigation

The home screen uses a central showcase stage with the selected fighter. Top bar: profile, account level, currencies and settings. Main destinations: Friends, Orders, Rating, Events, The Sanctuary, Collection, Mastery, Myth Gallery and Quests. Bottom navigation: Fighter, Mode, Season Pass and Play.

The interface must be original and visually consistent: deep charcoal/black backgrounds, abyss purple, crimson and celestial gold accents, readable typography, clear focus/pressed/disabled states, transition animations and responsive layouts.

## 8. Settings menu — complete category plan

All settings persist across sessions and are applied immediately where the feature exists. A setting that requires an unimplemented backend/audio system must be labelled as pending in development builds and must not pretend to work.

### General
- Language: English, Russian, Polish, Turkish; automatic device language when supported; manual override.
- Region/server selection and connection status.
- Account details, secure account linking, recovery and logout.
- Notifications master switch and per-category switches.
- Terms, privacy policy, support, credits and game version.

### Controls
- HUD layout editor and multiple saved layouts.
- Button size, opacity, position and reset.
- Movement joystick sensitivity and dead zone.
- Aim sensitivity and aim behavior.
- Auto-aim/assisted targeting toggle where allowed.
- Haptics/vibration.
- Left-handed/right-handed layout.

### Graphics
- Low, Medium, High and Ultra presets.
- 30/60/90/120 FPS only when supported by device/display.
- Texture quality, shadows, lighting, particles and effects quality.
- Auto graphics detection.
- Battery/energy saving mode.
- Reduced visual effects option.
- Dynamic resolution and thermal/performance fallback where supported.

### Audio
- Master, music, sound effects, character voices, interface and notification volume.
- Mute music during matches option.
- Separate voice/subtitle controls.

### Interface and accessibility
- Damage numbers, health bars, ability cooldown indicators and minimap.
- Text size and UI scale.
- Color-vision assistance palettes.
- Subtitles for voice lines.
- Reduced screen shake and reduced effect intensity.
- Tutorial hints on/off and replay tutorial.

### Privacy and safety
- Who can invite the player: everyone/friends/nobody.
- Who can send friend requests.
- Online status visibility.
- Private-message permissions.
- Order invitations and chat preferences.
- Block player and report player.
- Chat filtering and moderation controls.
- Age-appropriate defaults, privacy controls and safe communication settings.

### Notifications
Separate toggles for friend invites, friend messages, Order messages, season start/end, tournaments, events, completed quests, rewards, rating changes and important account/security notices.

### Additional
- Download optional assets over Wi-Fi/mobile data choice.
- Clear temporary cache (never delete account progress).
- Verify local game files/assets.
- Repeat tutorial.
- Performance/network diagnostics.
- Update history and credits.
- Streamer mode hides sensitive account details and selected notifications from capture.

## 9. Orders (guilds)

In-game name: **ORDERS / Ордена**.

Creation fields: name, emblem, colors, description, region, access type and minimum trophy requirement. Access types: open, request-to-join and invite-only.

Ranks: Founder, Leader, Deputy, Elder, Member. Each rank has explicit permissions. Order features: chat, pinned messages, system notices, team invitations, member list, activity history, moderation/reporting and message restrictions.

Order levels unlock social/cosmetic features only: chat presentation, emblem options, extra member capacity, club events, frames and statistics. No combat stat bonuses.

Weekly Order Wars compare the combined results of multiple teams. Server validates match participation and points to prevent score manipulation.

## 10. Friends and private rooms

Player identity includes unique game ID, nickname, avatar, status, trophies, selected fighter and Order. Add by ID using request/accept flow. Presence states: online, offline, in match, in room and do-not-disturb.

Party size is three for standard team modes. Party leader selects mode/map and invites friends. Private rooms support password or ID invitation, map/mode/player selection and (future) spectators. Friend chat requires secure transport, rate limits, reporting, blocking, filtering and server-side moderation before public release.

## 11. Ratings and leaderboards

Keep total trophies and competitive rating separate. Fighters may also have individual trophy counts. Competitive ranks: Bronze, Silver, Gold, Platinum, Diamond, Master and Ascended, each with divisions I–III where applicable.

Rating gains/losses consider match result and opponent strength. Seasonal rewards and partial seasonal reset are server-defined. Leaderboards: global, regional, Orders, friends and fighter-specific. Rating is calculated by server rules, never by generative AI.

## 12. Trophy road and match trophy rules

The first major Trophy Road milestone is **40,000 trophies**, but players may continue progressing beyond it. There are **200 reward milestones**, one every 200 trophies from 200 through 40,000. The detailed milestone reward table is the agreed project content and should be imported as structured data, not hard-coded into UI drawing functions.

Draft trophy gains/losses to balance in closed testing:
- 3v3 modes: win +8, loss −5.
- Showdown (8 players): 1st +10, 2nd +8, 3rd +6, 4th +4, 5th +2, 6th 0, 7th −2, 8th −4.
- PvE modes do not award trophies; they award resources and PvE rewards.
- Rewards are granted only for valid completed matches. Leaving, idling and disconnect abuse require server-side rules.

Beyond 40,000, add prestige milestones: 45k “Eternal Champion” avatar; 50k “Arena Sovereign” title; 55k “Supremacy” emote; 60k “Infinity” frame; 65k “Beyond Heaven” avatar; 70k “Absolute Power” victory pose; 75k “Abyss Legend” title; 80k entrance effect; 90k “Eternity” frame; 100k “Immortal” title. Continue with new rewards every 10k.

## 13. Trophy unlock progression

The agreed unlock sequence includes: 0 tutorial/training; 200 daily quests; 600 achievements; 1k Showdown; 1.4k Rookie Trial; 2k friends/invites; 3k Adam; 3.5k Battle for Eden; 4k Knockout; 5k seasonal trials; 5.2k Lost Paradise; 6k Moses; 6.5k Vault Heist; 7k Orders; 7.5k Parting the Seas; 8k fighter mastery; 9k Divine Conquest; 10k ranked mode; 10.5k War of Heaven; 11k Relic Hunt; 12k Gabriel; 12.5k Fall of the Herald; 13k Trials of the Gods; 14k Silver Judgement; 15k Order competitions; 15.5k Three Kingdoms; 16k Dominion; 17k seasonal bosses; 18k Lucifer Awakening; 19k advanced tournaments; 20k Lords of Worlds; 20.5k Wrath of Olympus; 21k advanced ranked trials; 22k Titan War; 23k Order tournaments; 24k Abyss Uprising; 25k Leviathan trial; 25.5k Leviathan Awakens; 26k advanced fighter statistics; 27k Monster War; 28k hard bosses; 29k Final Judgement; 30k Arena Legends tournament; 30.5k Gates of Apocalypse; 31k world trials; 32k Abaddon Uprising; 33k top-tier tournaments; 34k Final Battle; 35k Judgement of Gods; 35.5k War of Worlds; 36k Ascended trials; 37k Wrath of Zeus; 38k Lords of the Abyss; 39k Last Frontier; 40k Ascended prestige league.

## 14. Economy and The Sanctuary

Store name: **THE SANCTUARY / Святилище**. Sections: daily rotation, fighter gallery, treasure vault, seasonal offers and cosmetics.

Currencies:
- **Obols:** standard earnable currency.
- **Essence:** fighter progression resource.
- **Ichor:** premium-style currency that remains earnable through fair gameplay.
- **Souls:** trophy/progression points, not spendable currency.

No paid combat advantage. All fighters are unlockable by gameplay. Cosmetics use transparent direct prices. Avoid real-money random loot boxes, especially for a teen audience. Any random free reward must disclose odds, guarantee counters and duplicate compensation.

### Case types (free gameplay rewards)
- Divine Case: Obols 45%, Essence 30%, Ichor 5%, cosmetics 10%, fighter 10%.
- Mythic Case: Obols 30%, Essence 25%, Ichor 10%, cosmetics 15%, fighter 20%.
- Abyssal Case: Obols 20%, Essence 20%, Ichor 15%, cosmetics 20%, fighter 25%.

When a fighter reward is rolled, select an unowned fighter using the case's allowed class weighting. If all fighters are owned, grant a disclosed Essence/Obols compensation. Separate guarantee counters: Divine after 20 openings, Mythic after 15, Abyssal after 10. Show exact odds, counter, reward history and reward pool before opening. Cases are free gameplay rewards, not sold for real money.

Visual openings: Divine — gold light and feathers; Mythic — runes and violet portal; Abyssal — darkening, red cracks and fire. Optional pre-opening path: Heaven, Inferno or Balance; this is a preference/path choice and does not increase reward power or odds.

### Skins (13 agreed concepts)
1. Michael — “Heavenly Commander” — Divine — 2500 Obols.
2. Lucifer — “Emperor of the Fallen” — Divine — 2500 Obols.
3. Judas — “Silver Betrayer” — Epic — 1500 Obols.
4. Lilith — “Crimson Empress” — Divine — 2500 Obols.
5. Mary — “Heavenly Protector” — Epic — 1500 Obols.
6. Moses — “Lord of the Seas” — Divine — 2500 Obols.
7. Adam — “Guardian of Eden” — Special — 800 Obols.
8. Eve — “Flower of Eden” — Special — 800 Obols.
9. Gabriel — “Last Herald” — Epic — 1500 Obols.
10. Leviathan — “Sea Terror” — Divine — 2500 Obols.
11. Abaddon — “Lord of Destruction” — Epic — 1500 Obols.
12. Zeus — “Lord of Thunder” — Divine — 2500 Obols.
13. Anubis — “Judge of the Dead” — Epic — 1500 Obols.

Skin tiers are visual only: Special changes model/outfit/color/icon; Epic adds normal attack/Super effects, hit visuals and victory animation; Divine adds full visual redesign, model/movement, attack/Super effects, entrance, victory pose and profile card. Skins never alter combat stats. Permanent direct purchases; seasonal returns allowed. Store category: Skin Gallery.

## 15. Fighter progression

Fighter levels 1–11. Upgrade costs use Essence and Obols. Stat increases are moderate and capped. Mastery tracks fighter-specific achievements and cosmetic titles/frames/emotes. Two gadgets per fighter, limited charges per match. Two Star Powers per fighter, choose one before match. Late specialization offers two equally viable tactical styles. All combat abilities are gameplay unlocks; no paywall.

## 16. Quests and events

### Daily quest examples
- Play 1 match: 50 Obols.
- Play 3 matches: 100 Essence.
- Win 2 matches: 100 Obols.
- Hit enemies 30 times: 100 Essence.
- Use Super 5 times: 100 Obols.
- Play 2 matches with friends: 150 Essence.
- Win 1 3v3 match: 150 Obols.

### Weekly quest examples
- Play 20 matches: 500 Obols.
- Win 10 matches: 500 Essence.
- Play 10 matches with different fighters: Divine Case ×1.
- Win 5 matches with friends: 600 Obols.
- Defeat 2 PvE bosses: 700 Essence.
- Participate in an Order event: Mythic Case ×1.

### Event example: Lucifer Awakening
- Play 3 event matches: 300 Obols.
- Win 5 event matches: 400 Essence.
- Defeat the boss: “Seal of Lucifer” avatar.
- Complete the event chain: “Fallen Throne” emote.

Events unlock according to trophy progression. Some are seasonal/limited-time; permanent trials remain accessible.

## 17. Seasons and live operations

Season duration target: approximately 35–45 days. Each season has theme, maps, event rules, story chapters, pass, cosmetics and limited-time challenges. Themes include The Fallen, Wrath of Olympus, Egyptian Dominion, Apocalypse, Leviathan’s Rise and War of Heaven.

Season systems: faction war, daily/weekly/event quests, login streaks, map/mode rotation, Order events, rating season, replays, cosmetics, mastery and free cases. Avoid manipulative countdowns and paid random rewards.

## 18. Social, competitive and collection features

- Friends, Orders, private rooms and safe chat moderation.
- Global/regional/friends/Order/fighter leaderboards.
- Match history, replays and post-match statistics.
- Spectator mode (future, server-controlled and privacy-aware).
- Hall of Fame, tournaments and Order tournaments.
- Trials of the Gods and seasonal boss events.
- Emotes, victory scenes, collectible cards and fighter favorites.
- Profile customization and player reputation/fair-play rewards.
- Future global faction war may let players contribute to territory objectives; rewards must be cosmetic/social and fairly distributed.

## 19. Maps, artifacts and environment

- Multiple themed arenas with readable silhouettes and fair spawn placement.
- Destructible cover and selected environmental objects; destruction state is synchronized by the server.
- Pillars, switches, gates and dynamic obstacles.
- Match artifacts may include Spear of Destiny, Ark of the Covenant, Mjölnir, Trident of Poseidon and Ring of Solomon. These are temporary match/PvE mechanics with strict balance, clear pickup rules and server authority.
- Map hazards and interactive props must have telegraphs, collision rules and accessibility settings.

## 20. Audio and visual production

Audio asset categories: menu ambience, menu interaction, fighter selection, match start, movement/footsteps, each attack family, projectile travel, hit confirmation, shield, heal, Super activation, gadget, Star Power proc, objective capture, objective contest, vault damage, boss phase, boss warning, elimination, respawn, victory, defeat, reward reveal, currency, quest completion, notification and accessibility cues.

Every critical gameplay sound must have a distinct readable mix. Add volume controls for master/music/SFX/voices/UI. Avoid excessive overlapping sounds; use priority/ducking for boss warnings and critical events. Provide subtitles/captions for important voice and gameplay cues.

Visual content: fighter sprite/model sheets, attack and Super VFX, hit flashes, status effects, map tiles, props, UI icons, portraits, skins, victory poses, entrance effects, case animations, season illustrations and loading animation. Loading screen target animation 5–7 seconds with gold celestial spark, Abyss Arena emblem, heavenly wings/light on one side, crimson cracks/flame on the other, energy collision, portal, title and a real progress indicator. If loading takes longer, loop a calm animation. Rotating phrases: “Awakening ancient powers…”, “Opening the gates of the Abyss…”, “Summoning warriors…”, “Preparing the arena…”, “The world awaits its champion…”.

## 21. Technical architecture

### Client
- Android-first native package and touch input.
- Rendering, animation, audio mixer, UI, local settings, asset cache and local non-authoritative prediction.
- Versioned local cache; never treat client save data as authoritative for online currency/rating.
- Asset bundles split into core install and optional downloadable packs where platform policy permits.

### Backend
- Auth/account service and secure session tokens.
- Matchmaking and party service.
- Authoritative real-time match simulation.
- Inventory/economy/progression service.
- Friends/Orders/chat/presence service.
- Rating/leaderboard service.
- Quest/season/event configuration service.
- Moderation, reports, block lists and audit logs.
- Database backups, rate limits, telemetry and anti-cheat validation.

### Match server responsibilities
Server validates player movement bounds/speed, cooldowns, ammo, projectile creation, hit detection, damage, healing, shields, Super charge, objective scoring, deaths, respawns, match timer, result, trophies, rating and rewards. Clients never submit final match result or currency totals.

### Networking and reliability
Use authenticated sessions, encrypted transport, sequence numbers, server tick, interpolation, prediction reconciliation, reconnect window, idempotent reward grants and server-side event logs. Chat needs spam throttling, content filtering, report/block and moderator tools before public release.

### Data-driven content
Fighters, abilities, maps, modes, quests, reward tables, seasons, localization and cosmetics should live in versioned JSON/binary data or equivalent content tables, not scattered UI conditionals. Validate IDs and references at startup/build time. Add schema version and migration path.

## 22. Android quality and release requirements

- Responsive UI across phone/tablet resolutions and aspect ratios.
- Touch input tested on actual Android devices, not only desktop mouse emulation.
- Device capability detection and Low/Medium/High/Ultra presets.
- Frame pacing, thermal throttling response, memory budget and crash recovery.
- Android app icon, splash/loading flow, app name, package ID, permissions and signing configuration.
- Offline-safe training/menu where possible; online modes must clearly report connection status.
- Network data usage controls and downloadable optional content.
- Localization QA for English, Russian, Polish and Turkish; font must include Cyrillic, Polish and Turkish glyphs.
- Accessibility QA, privacy review, age-appropriate social defaults and store policy review.
- Release pipeline creates signed APK/AAB only after SDK/keystore setup; Windows build remains a secondary test artifact.

## 23. Existing prototype migration notes

The uploaded archive is a C++17/raylib prototype with a desktop-oriented 1280×720 UI, 33 legacy fighter records, three local bot modes, local text save, a simple friends/chat socket server and GitHub Actions builds for Windows/Linux. Its own README explicitly states that real-time network matches, Android build/touch controls and Cyrillic font support are not included.

Do not silently treat its legacy roster, five rarity tiers, Souls currency, Hell Pass, current trophy milestones or bot matches as the final agreed design. Migrate them to the approved class/faction/economy/season/trophy-road model. Keep the prototype as a playable development baseline only until the Android client and authoritative backend replace its limitations.

## 24. Acceptance criteria

A feature is complete only when:
- It has a real data model and validation.
- UI state, loading, error, empty and success states are implemented.
- It persists correctly when required.
- It works with touch on supported Android devices.
- It has localization keys for all launch languages.
- It has audio/visual feedback and accessibility behavior where relevant.
- Online-critical outcomes are server-authoritative.
- It has automated tests or a reproducible manual QA checklist.
- It handles disconnects, duplicate requests and invalid data safely.
- It does not grant rewards twice or lose progress after reconnect.

---

## 25. Implementation status of this delivery

This delivery preserves the uploaded prototype and adds a persistent settings foundation and this master specification. The settings UI currently supports saved language selection, graphics preset selection, FPS selection, UI scale, control sensitivity values, vibration preference, accessibility/interface toggles, privacy preference toggles and notification preference toggles. Audio values are saved but the audio mixer is not integrated yet. Several settings pages explicitly identify future server/Android-dependent work rather than pretending those systems are finished.

**Not yet implemented in this delivery:** Android APK/AAB packaging, touch joystick combat, Cyrillic font integration, the approved 33-fighter roster migration, all eight game modes, real-time authoritative PvP, production account service, full Orders/friends moderation, complete trophy road import, season backend, all audio/VFX assets and the complete content pipeline. These are the next development milestones, not completed features.
