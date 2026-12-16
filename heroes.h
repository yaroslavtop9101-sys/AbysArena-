#pragma once
#include "raylib.h"

// 18 residents of Heaven + 15 residents of Hell. Original designs inspired by scripture and demonology.
enum Side { ANGEL, DEMON };
enum Rarity { R_COMMON, R_RARE, R_EPIC, R_MYTHIC, R_LEGENDARY };
enum SuperType {
    S_NOVA, S_DASH, S_SHADOW, S_HEAL, S_SHIELD, S_TRUMPET, S_SMITE,
    S_METEOR, S_ORBS, S_HASTE, S_DRAIN, S_CHAINS, S_RAGE, S_BARRAGE
};

struct HeroDef {
    const char* name;
    const char* title;
    Side side;
    Rarity rarity;
    Color color;
    float hp, speed, dmg, range, projSpeed, reload;
    int pellets;
    float spread, radius;
    bool pierce;
    float lifesteal;   // fraction of damage dealt returned as health
    float slow;        // seconds of slow applied on hit
    SuperType sup;
    const char* supName;
    const char* desc;
    int unlock;        // souls on Path of Glory (0 = starter, -1 = cases only)
};

static const int NUM_HEROES = 33;

static const HeroDef HEROES[NUM_HEROES] = {
    // ---------------- COMMON
    {"ADAM", "The First Man", ANGEL, R_COMMON, {210, 170, 120, 255},
     3200, 225, 650, 400, 640, 1.0f, 1, 0.0f, 12, false, 0.0f, 0.0f,
     S_RAGE, "Primal Fury", "Thrown stones.\nSuper: 5s of double damage.", 0},
    {"EVE", "Mother of the Living", ANGEL, R_COMMON, {230, 120, 160, 255},
     2800, 240, 420, 420, 700, 0.85f, 3, 0.4f, 9, false, 0.0f, 0.0f,
     S_HEAL, "Garden Bloom", "Fruit volley.\nSuper: heal and regeneration.", 30},
    {"PETER", "Keeper of the Keys", ANGEL, R_COMMON, {150, 170, 200, 255},
     4000, 210, 600, 300, 620, 1.0f, 2, 0.2f, 13, false, 0.0f, 0.0f,
     S_SHIELD, "Gate Guard", "Key slashes, sturdy.\nSuper: damage shield.", 100},
    {"PAUL", "Apostle of Words", ANGEL, R_COMMON, {190, 150, 210, 255},
     2900, 230, 520, 480, 720, 1.05f, 1, 0.0f, 10, true, 0.0f, 0.0f,
     S_DASH, "Road to Damascus", "Piercing word-bolts.\nSuper: invulnerable dash.", 200},
    {"CAIN", "The First Murderer", DEMON, R_COMMON, {150, 60, 40, 255},
     3600, 225, 780, 340, 640, 1.1f, 1, 0.0f, 14, false, 0.0f, 0.0f,
     S_DRAIN, "Blood Debt", "Heavy bolt.\nSuper: 4s of 60% lifesteal.", 350},
    {"BELIAL", "The Lawless One", DEMON, R_COMMON, {120, 50, 90, 255},
     3000, 240, 480, 440, 740, 0.9f, 3, 0.3f, 9, false, 0.0f, 0.0f,
     S_HASTE, "Unbound", "Fast triple shots.\nSuper: haste and fast reload.", 500},
    // ---------------- RARE
    {"ABRAHAM", "Father of Nations", ANGEL, R_RARE, {220, 190, 110, 255},
     4300, 215, 560, 320, 600, 1.1f, 3, 0.6f, 11, false, 0.0f, 0.0f,
     S_SHIELD, "Covenant", "Wide short volley.\nSuper: damage shield.", 700},
    {"MOSES", "Staff of the Sea", ANGEL, R_RARE, {110, 170, 220, 255},
     3600, 225, 800, 520, 700, 1.2f, 1, 0.0f, 13, true, 0.0f, 0.8f,
     S_CHAINS, "Parting Waves", "Piercing wave, slows.\nSuper: slowing cone.", 1000},
    {"DAVID", "The Slinger King", ANGEL, R_RARE, {200, 160, 80, 255},
     2600, 240, 1000, 650, 900, 1.4f, 1, 0.0f, 9, false, 0.0f, 0.0f,
     S_SMITE, "Giant Slayer", "Long accurate sling.\nSuper: strike on nearest foe.", 1400},
    {"JOHN THE BAPTIST", "Voice in the Desert", ANGEL, R_RARE, {170, 200, 140, 255},
     3400, 235, 560, 420, 680, 0.95f, 1, 0.0f, 11, false, 0.3f, 0.0f,
     S_HEAL, "Baptism", "Shots heal 30%.\nSuper: heal and regeneration.", 1900},
    {"BELPHEGOR", "Demon of Sloth", DEMON, R_RARE, {120, 110, 60, 255},
     4600, 190, 620, 330, 560, 1.2f, 3, 0.5f, 13, false, 0.0f, 0.9f,
     S_DRAIN, "Lazy Leech", "Slow but huge. Slows foes.\nSuper: lifesteal.", 2500},
    {"ASTAROTH", "Duke of Hell", DEMON, R_RARE, {110, 60, 130, 255},
     3000, 230, 720, 500, 660, 1.1f, 1, 0.0f, 13, false, 0.0f, 0.7f,
     S_ORBS, "Orbs of Torment", "Slowing bolts.\nSuper: ring of slow orbs.", 3200},
    {"JUDAS", "The Betrayer", DEMON, R_RARE, {110, 90, 60, 255},
     2500, 265, 440, 400, 780, 0.8f, 2, 0.15f, 9, false, 0.0f, 0.0f,
     S_SHADOW, "Kiss of Betrayal", "Fast twin shots.\nSuper: blink and vanish.", 4000},
    {"BAAL", "The Storm Lord", DEMON, R_RARE, {80, 100, 170, 255},
     3400, 225, 760, 450, 700, 1.15f, 1, 0.0f, 13, false, 0.0f, 0.0f,
     S_BARRAGE, "Thunderstorm", "Heavy lightning bolt.\nSuper: storm barrage.", 5000},
    // ---------------- EPIC
    {"ELIJAH", "Chariot of Fire", ANGEL, R_EPIC, {240, 140, 60, 255},
     3300, 255, 700, 460, 800, 1.0f, 2, 0.25f, 12, false, 0.0f, 0.0f,
     S_METEOR, "Fire from Heaven", "Quick fire pairs.\nSuper: fireball at your cursor.", 6500},
    {"ENOCH", "Walked with God", ANGEL, R_EPIC, {180, 230, 230, 255},
     3000, 250, 640, 520, 780, 0.95f, 1, 0.0f, 10, true, 0.0f, 0.0f,
     S_SHADOW, "Vanish into Heaven", "Piercing light.\nSuper: blink and vanish.", 12000},
    {"SOLOMON", "The Wise King", ANGEL, R_EPIC, {230, 200, 90, 255},
     3600, 225, 620, 500, 700, 1.0f, 3, 0.3f, 11, false, 0.2f, 0.0f,
     S_ORBS, "Seals of Wisdom", "Triple shots, 20% lifesteal.\nSuper: ring of orbs.", -1},
    {"RAPHAEL", "Healer of Heaven", ANGEL, R_EPIC, {120, 230, 170, 255},
     3000, 235, 650, 480, 650, 1.0f, 1, 0.0f, 12, false, 0.45f, 0.0f,
     S_HEAL, "Healing Light", "Bolts heal 45%.\nSuper: big heal and regeneration.", -1},
    {"LILITH", "Mistress of Night", DEMON, R_EPIC, {170, 60, 200, 255},
     2400, 275, 380, 430, 760, 0.8f, 3, 0.35f, 9, false, 0.0f, 0.0f,
     S_SHADOW, "Shadow Step", "Fast claw volley.\nSuper: blink and vanish.", 9000},
    {"ASMODEUS", "Prince of Wrath", DEMON, R_EPIC, {200, 50, 90, 255},
     3500, 225, 780, 420, 680, 1.1f, 2, 0.3f, 12, false, 0.0f, 0.0f,
     S_RAGE, "Fury Unleashed", "Hard-hitting pairs.\nSuper: 5s of double damage.", -1},
    {"MEPHISTOPHELES", "The Tempter", DEMON, R_EPIC, {150, 40, 50, 255},
     2700, 240, 700, 560, 740, 1.1f, 1, 0.0f, 11, false, 0.25f, 0.8f,
     S_CHAINS, "Faustian Pact", "Slowing, draining bolt.\nSuper: slowing cone.", -1},
    // ---------------- MYTHIC
    {"GABRIEL", "Herald of the Trumpet", ANGEL, R_MYTHIC, {120, 180, 255, 255},
     2200, 225, 1300, 820, 1100, 1.6f, 1, 0.0f, 8, true, 0.0f, 0.0f,
     S_TRUMPET, "Last Trumpet", "Piercing sniper beam.\nSuper: giant sound wave.", 18000},
    {"URIEL", "Flame of God", ANGEL, R_MYTHIC, {255, 150, 60, 255},
     3400, 230, 820, 500, 720, 1.0f, 2, 0.25f, 12, false, 0.0f, 0.0f,
     S_SMITE, "Sun's Judgement", "Strong flame pairs.\nSuper: strike on nearest foe.", -1},
    {"MARY", "Mother of Mercy", ANGEL, R_MYTHIC, {120, 180, 240, 255},
     4200, 225, 380, 420, 600, 0.9f, 1, 0.0f, 16, false, 0.8f, 0.0f,
     S_HEAL, "Blessed Light", "Gentle light, heals 80%.\nSuper: big heal.", -1},
    {"MAMMON", "Prince of Greed", DEMON, R_MYTHIC, {210, 150, 30, 255},
     5200, 185, 330, 310, 600, 1.3f, 5, 0.75f, 9, false, 0.0f, 0.0f,
     S_SHIELD, "Golden Vault", "Coin shotgun, huge health.\nSuper: golden shield.", -1},
    {"BEELZEBUB", "Lord of the Flies", DEMON, R_MYTHIC, {80, 110, 40, 255},
     4400, 210, 560, 380, 620, 1.0f, 3, 0.5f, 12, false, 0.0f, 0.0f,
     S_ORBS, "Swarm of Flies", "Fly swarm volley.\nSuper: ring of orbs.", -1},
    {"LEVIATHAN", "Serpent of the Deep", DEMON, R_MYTHIC, {40, 110, 140, 255},
     5000, 200, 900, 420, 640, 1.3f, 1, 0.0f, 18, true, 0.0f, 0.8f,
     S_CHAINS, "Tidal Maw", "Huge piercing wave, slows.\nSuper: slowing cone.", 25000},
    {"AZAZEL", "Lord of the Wasteland", DEMON, R_MYTHIC, {205, 45, 45, 255},
     3000, 230, 900, 520, 620, 1.2f, 1, 0.0f, 14, false, 0.0f, 0.0f,
     S_NOVA, "Hellfire Nova", "Heavy fireball.\nSuper: ring of flame.", -1},
    // ---------------- LEGENDARY
    {"MICHAEL", "Captain of the Host", ANGEL, R_LEGENDARY, {240, 200, 60, 255},
     4200, 215, 700, 270, 700, 0.9f, 3, 0.55f, 16, true, 0.0f, 0.0f,
     S_DASH, "Holy Charge", "Piercing sword waves.\nSuper: invulnerable dash.", -1},
    {"METATRON", "Scribe of Heaven", ANGEL, R_LEGENDARY, {200, 200, 255, 255},
     3800, 230, 760, 540, 820, 0.9f, 3, 0.3f, 11, false, 0.2f, 0.0f,
     S_BARRAGE, "Cube of Creation", "Fast triple bolts, lifesteal.\nSuper: barrage.", -1},
    {"SANDALPHON", "Prayer Weaver", ANGEL, R_LEGENDARY, {170, 130, 230, 255},
     3300, 240, 700, 600, 900, 0.8f, 2, 0.15f, 10, true, 0.0f, 0.0f,
     S_HASTE, "Prayer Wings", "Rapid piercing pairs.\nSuper: haste and fast reload.", -1},
    {"LUCIFER", "The Morning Star", DEMON, R_LEGENDARY, {255, 90, 40, 255},
     4000, 235, 1000, 520, 800, 1.0f, 2, 0.2f, 14, true, 0.2f, 0.0f,
     S_METEOR, "Fall of the Morning Star", "Piercing hellfire pairs.\nSuper: fireball at cursor.", 40000},
    {"ABADDON", "Angel of the Abyss", DEMON, R_LEGENDARY, {90, 40, 60, 255},
     4800, 215, 900, 400, 700, 1.1f, 3, 0.45f, 13, true, 0.0f, 0.7f,
     S_NOVA, "Bottomless Pit", "Piercing locust swarm.\nSuper: ring of flame.", -1}
};
