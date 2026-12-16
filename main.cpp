// ABYSS ARENA - top-down arena brawler (C++17 + raylib 5)
// Heaven vs Hell. 33 fighters, 3 modes, Path of Glory, Hell Pass, cases, friends + chat.
// Match controls: WASD move | mouse aim | LMB shoot | SPACE or RMB super | SHIFT gadget | Z X C V emotes | ESC leave
#include "raylib.h"
#include "raymath.h"
#include "heroes.h"
#include "net.h"
#include "platform.h"
#include "ui.h"
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>
#include <ctime>

static const int SW = 1280;
static const int SH = 720;
static const float WORLD = 2400.0f;
static const Vector2 CENTER = {1200.0f, 1200.0f};

enum GameState { ST_REG, ST_HOME, ST_HEROES, ST_ROAD, ST_SHOP, ST_PASS, ST_CASE, ST_FRIENDS, ST_SETTINGS, ST_PLAY, ST_OVER };
enum Mode { M_SHOWDOWN, M_KNOCKOUT, M_HEIST };
enum RewardType { RW_OBOLS, RW_ESSENCE, RW_ICHOR, RW_CASE, RW_HERO };

static const char* MODE_NAMES[3] = {"SHOWDOWN", "KNOCKOUT 3v3", "VAULT HEIST 3v3"};
static const char* MODE_DESC[3] = {
    "8 fighters, last one standing wins.\nCollect soul orbs. Hellfire closes in.",
    "3v3, no respawns. First team to win\n2 rounds takes the match.",
    "3v3, respawns. Destroy the enemy vault\nor leave yours with more health."};
static const Color RARITY_COL[5] = {{170, 170, 170, 255}, {80, 150, 255, 255}, {180, 90, 255, 255},
                                    {255, 90, 70, 255}, {255, 200, 50, 255}};
static const char* RARITY_NAME[5] = {"COMMON", "RARE", "EPIC", "MYTHIC", "LEGENDARY"};

// ---------------------------------------------------------------- data types
struct Brawler {
    Vector2 pos{0, 0}, vel{0, 0}, aim{1, 0}, goal{0, 0}, dashDir{1, 0};
    int hero = 0, team = 0, level = 1;
    float hp = 1, maxHp = 1, ammo = 3, superCh = 0;
    float gadgetCd = 0, gadgetActive = 0;
    int gadgetCharges = 2;
    float shotCd = 0, shield = 0, dash = 0, stealth = 0, reveal = 0, flash = 0, regen = 0;
    float dashHitCd = 0, aiTimer = 0, strafe = 1;
    float slow = 0, haste = 0, drain = 0, rage = 0, respawn = 0, emoteT = 0;
    int emote = 0, cubes = 0, kills = 0;
    bool alive = true, isPlayer = false;
    std::string name;
    float radius = 22;
};

struct Proj {
    Vector2 pos{0, 0}, vel{0, 0};
    float dmg = 0, life = 0, radius = 8, lifesteal = 0, slow = 0;
    int owner = 0;
    bool pierce = false;
    Color col = WHITE;
    std::vector<int> hit;
};

struct Reward { int type; int amount; };
struct RoadTier { int souls; Reward r; };

struct Profile {
    std::string nick;
    int age = 0, id = 0;
    int souls = 0, obols = 300, essence = 100, ichor = 20, freeCases = 1, passXp = 0;
    bool passPremium = false;
    bool unlocked[NUM_HEROES] = {};
    int level[NUM_HEROES] = {};
    std::string roadClaimed, passFree, passPrem;
    int selHero = 0, lastDaily = -1;
    std::string server = "127.0.0.1:7777";
    bool registered = false;
};

struct Friend { int id; std::string nick; bool online; };

// Persistent Android-friendly client preferences. Values are applied immediately.
struct GameSettings {
    int language = 1;             // 0 English, 1 Russian, 2 Polish, 3 Turkish
    int graphics = 2;             // 0 low, 1 medium, 2 high, 3 ultra
    int targetFps = 60;           // 30/60/90/120 (device may clamp)
    int uiScale = 100;             // percent
    int joystickSensitivity = 100;
    int aimSensitivity = 100;
    int musicVolume = 70;
    int sfxVolume = 85;
    int voiceVolume = 85;
    int uiVolume = 75;
    bool vibration = true;
    bool damageNumbers = true;
    bool showHealthBars = true;
    bool showHints = true;
    bool autoGraphics = false;
    bool energySaving = false;
    bool reducedEffects = false;
    bool streamerMode = false;
    bool subtitles = true;
    bool colorAssist = false;
    bool notifications = true;
    bool inviteFriends = true;
    bool friendRequests = true;
    bool showOnline = true;
    bool privateMessages = false;
    bool chatFilter = true;
};
struct ChatMsg { bool mine; std::string text; int emote; };

// ---------------------------------------------------------------- globals
static Profile P;
static GameSettings GS;
static int settingsTab = 0;
static float settingsScroll = 0.0f;
static std::vector<RoadTier> road;
static std::vector<Brawler> bs;
static std::vector<Proj> ps;
static std::vector<Rectangle> walls, bushes;
static std::vector<Vector2> cubesPos;
static Rectangle safeRect[2];
static float safeHp[2] = {0, 0};
static const float SAFE_MAX = 14000.0f;
static const float HEIST_LIMIT = 150.0f;

static GameState state = ST_REG;
static Mode mode = M_SHOWDOWN;
static int selMode = 0;
static float zoneR = 1700.0f, matchTime = 0.0f, endTimer = -1.0f;
static int playerRank = 0, roundWins[2] = {0, 0}, roundNum = 1;
static bool playerWon = false, matchRewarded = false;
static int rewSouls = 0, rewObols = 0, rewEss = 0, rewXp = 0;
static Vector2 camTarget = CENTER;

static int focusId = 0;
static std::string regNick, regAge, regMsg;
static int viewHero = 0;
static float heroScroll = 0, roadScroll = 0, passScroll = 0;
static int caseHero = 0;
static float spinT = 0;
static std::string caseMsg;

static std::vector<Friend> friendsList;
static std::vector<std::pair<int, std::string>> reqs;
static std::map<int, std::vector<ChatMsg>> chats;
static int chatWith = 0;
static std::string netStatus = "Offline", fAdd, fChat, shopMsg;

// Multi-touch combat input (Android): left thumb moves, right thumb aims/fires.
static Vector2 touchMove = {0, 0};
static Vector2 touchAim = {0, 0};
static bool touchMoveActive = false, touchAimActive = false, touchSuperPressed = false;
static int touchMoveId = -1, touchAimId = -1;
static Vector2 touchMoveOrigin = {118, 570};
static Vector2 touchAimOrigin = {SW - 300.0f, 570};
static const float TOUCH_STICK_RADIUS = 78.0f;
static bool touchSuperHeld = false;
static bool touchGadgetPressed = false, touchGadgetHeld = false;

// ---------------------------------------------------------------- helpers
static float frand(float a, float b) {
    return a + (b - a) * ((float)GetRandomValue(0, 10000) / 10000.0f);
}

static void tri(Vector2 a, Vector2 b, Vector2 c, Color col) {
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);
}

static float lvlMult(int lvl) { return 1.0f + 0.05f * (float)(lvl - 1); }
static float dmgMult(const Brawler& b) {
    return (1.0f + 0.1f * (float)b.cubes) * lvlMult(b.level) * (b.rage > 0 ? 1.8f : 1.0f);
}

static bool circleRect(Vector2 c, float r, Rectangle R, Vector2* push) {
    float cx = Clamp(c.x, R.x, R.x + R.width);
    float cy = Clamp(c.y, R.y, R.y + R.height);
    float dx = c.x - cx, dy = c.y - cy;
    float d2 = dx * dx + dy * dy;
    if (d2 >= r * r) return false;
    if (push) {
        float d = sqrtf(d2);
        if (d > 0.0001f) {
            *push = {dx / d * (r - d), dy / d * (r - d)};
        } else {
            float l = c.x - R.x, rr = R.x + R.width - c.x;
            float t = c.y - R.y, b = R.y + R.height - c.y;
            float m = fminf(fminf(l, rr), fminf(t, b));
            if (m == l) *push = {-(l + r), 0};
            else if (m == rr) *push = {rr + r, 0};
            else if (m == t) *push = {0, -(t + r)};
            else *push = {0, b + r};
        }
    }
    return true;
}

static void resolveWalls(Vector2& p, float r) {
    for (const Rectangle& w : walls) {
        Vector2 pu;
        if (circleRect(p, r, w, &pu)) p = Vector2Add(p, pu);
    }
    p.x = Clamp(p.x, r, WORLD - r);
    p.y = Clamp(p.y, r, WORLD - r);
}

static bool blockedPoint(Vector2 p, float r) {
    for (const Rectangle& w : walls)
        if (circleRect(p, r, w, nullptr)) return true;
    return false;
}

static bool inBush(Vector2 p) {
    for (const Rectangle& b : bushes)
        if (CheckCollisionPointRec(p, b)) return true;
    return false;
}

static int aliveCount() {
    int n = 0;
    for (const Brawler& b : bs) if (b.alive) n++;
    return n;
}

static int aliveTeam(int t) {
    int n = 0;
    for (const Brawler& b : bs) if (b.alive && b.team == t) n++;
    return n;
}

static bool canSee(const Brawler& obs, const Brawler& t, float viewRange) {
    if (obs.team == t.team) return true;
    float d = Vector2Distance(obs.pos, t.pos);
    if (d > viewRange) return false;
    if (t.reveal > 0) return true;
    bool hidden = inBush(t.pos) || t.stealth > 0;
    if (hidden && d > 170.0f) return false;
    return true;
}

static Vector2 rectCenter(Rectangle r) { return {r.x + r.width / 2, r.y + r.height / 2}; }

// ---------------------------------------------------------------- emotes and hero icons
static void drawEmote(int idx, Vector2 c, float r) {
    Color face = {250, 210, 70, 255};
    if (idx == 2) face = {235, 90, 70, 255};
    if (idx == 5) face = {255, 170, 200, 255};
    if (idx == 6) face = {235, 235, 235, 255};
    if (idx == 7) face = {90, 200, 120, 255};
    DrawCircleV(c, r, face);
    DrawCircleLines((int)c.x, (int)c.y, r, BLACK);
    float e = r * 0.32f;
    Vector2 mouthC = {c.x, c.y + r * 0.05f};
    switch (idx) {
        case 0:
            DrawCircleV({c.x - e, c.y - e * 0.6f}, r * 0.11f, BLACK);
            DrawCircleV({c.x + e, c.y - e * 0.6f}, r * 0.11f, BLACK);
            DrawRing(mouthC, r * 0.38f, r * 0.5f, 20, 160, 16, BLACK);
            break;
        case 1:
            DrawLineEx({c.x - e * 1.4f, c.y - e * 0.6f}, {c.x - e * 0.6f, c.y - e * 0.6f}, 3, BLACK);
            DrawLineEx({c.x + e * 0.6f, c.y - e * 0.6f}, {c.x + e * 1.4f, c.y - e * 0.6f}, 3, BLACK);
            DrawRing(mouthC, 0, r * 0.5f, 0, 180, 16, BLACK);
            break;
        case 2:
            DrawLineEx({c.x - e * 1.5f, c.y - e * 1.4f}, {c.x - e * 0.3f, c.y - e * 0.8f}, 3, BLACK);
            DrawLineEx({c.x + e * 1.5f, c.y - e * 1.4f}, {c.x + e * 0.3f, c.y - e * 0.8f}, 3, BLACK);
            DrawCircleV({c.x - e, c.y - e * 0.3f}, r * 0.1f, BLACK);
            DrawCircleV({c.x + e, c.y - e * 0.3f}, r * 0.1f, BLACK);
            DrawRing({c.x, c.y + r * 0.5f}, r * 0.28f, r * 0.4f, 200, 340, 16, BLACK);
            break;
        case 3:
            DrawCircleV({c.x - e, c.y - e * 0.6f}, r * 0.1f, BLACK);
            DrawCircleV({c.x + e, c.y - e * 0.6f}, r * 0.1f, BLACK);
            DrawRing({c.x, c.y + r * 0.5f}, r * 0.28f, r * 0.4f, 200, 340, 16, BLACK);
            DrawCircleV({c.x + e, c.y + e * 0.5f}, r * 0.12f, SKYBLUE);
            break;
        case 4:
            DrawRectangle((int)(c.x - r * 0.7f), (int)(c.y - r * 0.35f), (int)(r * 1.4f), (int)(r * 0.38f), BLACK);
            DrawRing(mouthC, r * 0.38f, r * 0.5f, 20, 160, 16, BLACK);
            break;
        case 5:
            DrawCircleV({c.x - r * 0.25f, c.y - r * 0.1f}, r * 0.3f, RED);
            DrawCircleV({c.x + r * 0.25f, c.y - r * 0.1f}, r * 0.3f, RED);
            tri({c.x - r * 0.5f, c.y}, {c.x + r * 0.5f, c.y}, {c.x, c.y + r * 0.6f}, RED);
            break;
        case 6:
            DrawCircleV({c.x - e, c.y - e * 0.4f}, r * 0.2f, BLACK);
            DrawCircleV({c.x + e, c.y - e * 0.4f}, r * 0.2f, BLACK);
            tri({c.x - r * 0.08f, c.y + r * 0.1f}, {c.x + r * 0.08f, c.y + r * 0.1f}, {c.x, c.y - r * 0.05f}, BLACK);
            for (int k = -2; k <= 2; k++)
                DrawLineEx({c.x + k * r * 0.15f, c.y + r * 0.4f}, {c.x + k * r * 0.15f, c.y + r * 0.65f}, 2, BLACK);
            break;
        default: {
            int fs = (int)(r * 0.9f);
            DrawText("GG", (int)(c.x - MeasureText("GG", fs) / 2), (int)(c.y - fs / 2), fs, BLACK);
        } break;
    }
}

static void drawHeroIcon(Vector2 p, float r, int hero, Vector2 aim, float alpha, bool flash) {
    const HeroDef& h = HEROES[hero];
    Color body = Fade(flash ? WHITE : h.color, alpha);
    float x = p.x, y = p.y;
    if (h.side == ANGEL) {
        DrawEllipse((int)(x - r - 6), (int)y, r * 0.55f, r * 0.9f, Fade(RAYWHITE, 0.85f * alpha));
        DrawEllipse((int)(x + r + 6), (int)y, r * 0.55f, r * 0.9f, Fade(RAYWHITE, 0.85f * alpha));
    } else {
        Color horn = Fade(Color{60, 10, 10, 255}, alpha);
        tri({x - r * 0.7f, y - r * 0.6f}, {x - r * 0.3f, y - r * 0.95f}, {x - r * 1.1f, y - r * 1.6f}, horn);
        tri({x + r * 0.7f, y - r * 0.6f}, {x + r * 0.3f, y - r * 0.95f}, {x + r * 1.1f, y - r * 1.6f}, horn);
    }
    DrawCircleV(p, r, body);
    DrawCircleLines((int)x, (int)y, r, Fade(BLACK, alpha));
    Vector2 perp = {-aim.y, aim.x};
    for (int s = -1; s <= 1; s += 2) {
        Vector2 e = Vector2Add(p, Vector2Add(Vector2Scale(aim, r * 0.36f), Vector2Scale(perp, r * 0.32f * (float)s)));
        DrawCircleV(e, r * 0.2f, Fade(WHITE, alpha));
        DrawCircleV(Vector2Add(e, Vector2Scale(aim, r * 0.07f)), r * 0.1f, Fade(BLACK, alpha));
    }
    if (h.side == ANGEL) {
        DrawEllipseLines((int)x, (int)(y - r - r * 0.4f), r * 0.5f, r * 0.18f, Fade(GOLD, alpha));
        DrawEllipseLines((int)x, (int)(y - r - r * 0.45f), r * 0.5f, r * 0.18f, Fade(GOLD, alpha));
    }
}

// ---------------------------------------------------------------- UI widgets
static bool Btn(Rectangle r, const char* t, int fs = 24, Color base = Color{150, 40, 40, 255}, bool enabled = true) {
    Vector2 m = GetMousePosition();
    bool hov = enabled && CheckCollisionPointRec(m, r);
    UiButton(r, t, fs, base, enabled, hov && IsMouseButtonDown(MOUSE_BUTTON_LEFT));
    return hov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// kind: 0 printable ascii, 1 digits, 2 nickname chars, 3 host chars
static bool TextField(Rectangle r, std::string& s, int maxLen, int kind, int id, const char* hint = "") {
    Vector2 m = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(m, r)) focusId = id;
        else if (focusId == id) focusId = 0;
    }
    bool enter = false;
#ifdef PLATFORM_ANDROID
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, r)) {
        kbTarget = &s; kbMax = maxLen; kbKind = kind; kbId = id;
    }
    if (kbDone == id) { kbDone = 0; focusId = 0; enter = true; }
#endif
    bool focus = (focusId == id);
    if (focus) {
        int ch;
        while ((ch = GetCharPressed()) > 0) {
            bool ok = false;
            if (ch < 128) {
                if (kind == 1) ok = (ch >= '0' && ch <= '9');
                else if (kind == 2) ok = (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
                else if (kind == 3) ok = (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '.' || ch == '-' || ch == ':';
                else ok = (ch >= 32 && ch <= 125);
            }
            if (ok && (int)s.size() < maxLen) s.push_back((char)ch);
        }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !s.empty()) s.pop_back();
        if (IsKeyPressed(KEY_ENTER)) enter = true;
    }
    DrawRectangleRec(r, Color{30, 14, 22, 255});
    DrawRectangleLinesEx(r, 2, focus ? GOLD : Color{110, 70, 80, 255});
    int fs = (int)(r.height * 0.5f);
    if (s.empty() && !focus) {
        DrawText(hint, (int)r.x + 10, (int)(r.y + (r.height - (float)fs) / 2), fs, Color{110, 90, 100, 255});
    } else {
        std::string shown = s;
        if (focus && ((int)(GetTime() * 2.0)) % 2 == 0) shown += "|";
        DrawText(shown.c_str(), (int)r.x + 10, (int)(r.y + (r.height - (float)fs) / 2), fs, WHITE);
    }
    return enter;
}

static void drawTopBar(const char* title) {
    DrawRectangleGradientV(0, 0, SW, 70, Color{8, 2, 10, 240}, Color{40, 14, 30, 200});
    DrawRectangle(0, 68, SW, 2, Color{232, 188, 92, 255});
    DrawText(title, 20, 16, 32, WHITE);
    DrawText(TextFormat("SOULS %d", P.souls), SW - 720, 22, 22, Color{200, 160, 255, 255});
    DrawText(TextFormat("OBOLS %d", P.obols), SW - 540, 22, 22, GOLD);
    DrawText(TextFormat("ESSENCE %d", P.essence), SW - 380, 22, 22, SKYBLUE);
    DrawText(TextFormat("ICHOR %d", P.ichor), SW - 190, 22, 22, Color{255, 120, 160, 255});
}

static bool BackBtn() { return Btn({20, 664, 150, 44}, "BACK", 22, Color{90, 40, 50, 255}); }

// ---------------------------------------------------------------- profile, save, road, pass
static void fixSizes() {
    P.roadClaimed.resize(road.size(), '0');
    P.passFree.resize(30, '0');
    P.passPrem.resize(30, '0');
}

static void initProfile() {
    P = Profile();
    for (int i = 0; i < NUM_HEROES; i++) { P.unlocked[i] = false; P.level[i] = 1; }
    P.unlocked[0] = true;
    fixSizes();
}

static void saveProfile() {
    if (!P.registered) return;
    std::string s;
    auto add = [&](const char* k, const std::string& v) { s += k; s += "="; s += v; s += "\n"; };
    add("nick", P.nick);
    add("age", std::to_string(P.age));
    add("id", std::to_string(P.id));
    add("souls", std::to_string(P.souls));
    add("obols", std::to_string(P.obols));
    add("essence", std::to_string(P.essence));
    add("ichor", std::to_string(P.ichor));
    add("cases", std::to_string(P.freeCases));
    add("passxp", std::to_string(P.passXp));
    add("premium", P.passPremium ? "1" : "0");
    add("sel", std::to_string(P.selHero));
    add("daily", std::to_string(P.lastDaily));
    add("server", P.server);
    add("cfg_language", std::to_string(GS.language));
    add("cfg_graphics", std::to_string(GS.graphics));
    add("cfg_fps", std::to_string(GS.targetFps));
    add("cfg_ui_scale", std::to_string(GS.uiScale));
    add("cfg_joy_sens", std::to_string(GS.joystickSensitivity));
    add("cfg_aim_sens", std::to_string(GS.aimSensitivity));
    add("cfg_music", std::to_string(GS.musicVolume));
    add("cfg_sfx", std::to_string(GS.sfxVolume));
    add("cfg_voice", std::to_string(GS.voiceVolume));
    add("cfg_ui_volume", std::to_string(GS.uiVolume));
    add("cfg_vibration", GS.vibration ? "1" : "0");
    add("cfg_damage", GS.damageNumbers ? "1" : "0");
    add("cfg_health", GS.showHealthBars ? "1" : "0");
    add("cfg_hints", GS.showHints ? "1" : "0");
    add("cfg_auto_graphics", GS.autoGraphics ? "1" : "0");
    add("cfg_energy", GS.energySaving ? "1" : "0");
    add("cfg_effects", GS.reducedEffects ? "1" : "0");
    add("cfg_streamer", GS.streamerMode ? "1" : "0");
    add("cfg_subtitles", GS.subtitles ? "1" : "0");
    add("cfg_color_assist", GS.colorAssist ? "1" : "0");
    add("cfg_notifications", GS.notifications ? "1" : "0");
    add("cfg_invites", GS.inviteFriends ? "1" : "0");
    add("cfg_requests", GS.friendRequests ? "1" : "0");
    add("cfg_online", GS.showOnline ? "1" : "0");
    add("cfg_private", GS.privateMessages ? "1" : "0");
    add("cfg_chat_filter", GS.chatFilter ? "1" : "0");
    std::string u, l;
    for (int i = 0; i < NUM_HEROES; i++) {
        u += P.unlocked[i] ? '1' : '0';
        l += std::to_string(P.level[i]);
        if (i < NUM_HEROES - 1) l += ",";
    }
    add("unlocked", u);
    add("levels", l);
    add("road", P.roadClaimed);
    add("passfree", P.passFree);
    add("passprem", P.passPrem);
    SaveFileText("abyss_save.txt", (char*)s.c_str());
}

static bool loadProfile() {
    if (!FileExists("abyss_save.txt")) return false;
    char* txt = LoadFileText("abyss_save.txt");
    if (!txt) return false;
    std::string content(txt);
    UnloadFileText(txt);
    std::istringstream in(content);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        int n = atoi(v.c_str());
        if (k == "nick") P.nick = v;
        else if (k == "age") P.age = n;
        else if (k == "id") P.id = n;
        else if (k == "souls") P.souls = std::max(0, n);
        else if (k == "obols") P.obols = n;
        else if (k == "essence") P.essence = n;
        else if (k == "ichor") P.ichor = n;
        else if (k == "cases") P.freeCases = n;
        else if (k == "passxp") P.passXp = n;
        else if (k == "premium") P.passPremium = (n == 1);
        else if (k == "sel") P.selHero = std::max(0, std::min(NUM_HEROES - 1, n));
        else if (k == "daily") P.lastDaily = n;
        else if (k == "server") P.server = v;
        else if (k == "cfg_language") GS.language = Clamp(n, 0, 3);
        else if (k == "cfg_graphics") GS.graphics = Clamp(n, 0, 3);
        else if (k == "cfg_fps") GS.targetFps = (n == 30 || n == 60 || n == 90 || n == 120) ? n : 60;
        else if (k == "cfg_ui_scale") GS.uiScale = Clamp(n, 80, 120);
        else if (k == "cfg_joy_sens") GS.joystickSensitivity = Clamp(n, 50, 150);
        else if (k == "cfg_aim_sens") GS.aimSensitivity = Clamp(n, 50, 150);
        else if (k == "cfg_music") GS.musicVolume = Clamp(n, 0, 100);
        else if (k == "cfg_sfx") GS.sfxVolume = Clamp(n, 0, 100);
        else if (k == "cfg_voice") GS.voiceVolume = Clamp(n, 0, 100);
        else if (k == "cfg_ui_volume") GS.uiVolume = Clamp(n, 0, 100);
        else if (k == "cfg_vibration") GS.vibration = n != 0;
        else if (k == "cfg_damage") GS.damageNumbers = n != 0;
        else if (k == "cfg_health") GS.showHealthBars = n != 0;
        else if (k == "cfg_hints") GS.showHints = n != 0;
        else if (k == "cfg_auto_graphics") GS.autoGraphics = n != 0;
        else if (k == "cfg_energy") GS.energySaving = n != 0;
        else if (k == "cfg_effects") GS.reducedEffects = n != 0;
        else if (k == "cfg_streamer") GS.streamerMode = n != 0;
        else if (k == "cfg_subtitles") GS.subtitles = n != 0;
        else if (k == "cfg_color_assist") GS.colorAssist = n != 0;
        else if (k == "cfg_notifications") GS.notifications = n != 0;
        else if (k == "cfg_invites") GS.inviteFriends = n != 0;
        else if (k == "cfg_requests") GS.friendRequests = n != 0;
        else if (k == "cfg_online") GS.showOnline = n != 0;
        else if (k == "cfg_private") GS.privateMessages = n != 0;
        else if (k == "cfg_chat_filter") GS.chatFilter = n != 0;
        else if (k == "unlocked") {
            for (int i = 0; i < NUM_HEROES && i < (int)v.size(); i++) P.unlocked[i] = (v[i] == '1');
        } else if (k == "levels") {
            std::istringstream ls(v);
            std::string t;
            int i = 0;
            while (i < NUM_HEROES && std::getline(ls, t, ',')) {
                P.level[i] = std::max(1, std::min(11, atoi(t.c_str())));
                i++;
            }
        } else if (k == "road") P.roadClaimed = v;
        else if (k == "passfree") P.passFree = v;
        else if (k == "passprem") P.passPrem = v;
    }
    if (P.nick.empty() || P.id == 0) return false;
    P.unlocked[0] = true;
    P.registered = true;
    fixSizes();
    return true;
}

static void buildRoad() {
    std::vector<int> th;
    for (int s = 50; s <= 500; s += 50) th.push_back(s);
    for (int s = 600; s <= 2000; s += 100) th.push_back(s);
    for (int s = 2250; s <= 6000; s += 250) th.push_back(s);
    for (int s = 6500; s <= 14000; s += 500) th.push_back(s);
    for (int s = 15000; s <= 40000; s += 1000) th.push_back(s);
    for (int i = 0; i < NUM_HEROES; i++)
        if (HEROES[i].unlock > 0) th.push_back(HEROES[i].unlock);
    std::sort(th.begin(), th.end());
    th.erase(std::unique(th.begin(), th.end()), th.end());
    road.clear();
    int idx = 0;
    for (int t : th) {
        RoadTier rt;
        rt.souls = t;
        int hero = -1;
        for (int i = 0; i < NUM_HEROES; i++)
            if (HEROES[i].unlock == t) hero = i;
        float scale = 1.0f + (float)t / 2000.0f;
        if (hero >= 0) rt.r = {RW_HERO, hero};
        else {
            switch (idx % 5) {
                case 0: rt.r = {RW_OBOLS, (int)(50 * scale)}; break;
                case 1: rt.r = {RW_ESSENCE, (int)(20 * scale)}; break;
                case 2: rt.r = {RW_OBOLS, (int)(80 * scale)}; break;
                case 3: rt.r = {RW_ICHOR, 5 + t / 2000}; break;
                default: rt.r = {RW_CASE, 1}; break;
            }
        }
        road.push_back(rt);
        idx++;
    }
}

static Reward passReward(int t, bool prem) {
    if (!prem) {
        if (t % 3 == 0) return {RW_ESSENCE, 30 + t * 2};
        return {RW_OBOLS, 60 + t * 10};
    }
    if (t % 5 == 0) return {RW_CASE, 1};
    if (t % 2 == 0) return {RW_ICHOR, 5 + t / 3};
    return {RW_OBOLS, 150 + t * 15};
}

static const char* rewardText(const Reward& r) {
    switch (r.type) {
        case RW_OBOLS: return TextFormat("%d Obols", r.amount);
        case RW_ESSENCE: return TextFormat("%d Essence", r.amount);
        case RW_ICHOR: return TextFormat("%d Ichor", r.amount);
        case RW_CASE: return TextFormat("Free Case x%d", r.amount);
        default: return TextFormat("FIGHTER: %s", HEROES[r.amount].name);
    }
}

static std::string giveHero(int h) {
    if (!P.unlocked[h]) {
        P.unlocked[h] = true;
        return "NEW FIGHTER UNLOCKED!";
    }
    static const int ess[5] = {20, 50, 120, 300, 800};
    int e = ess[HEROES[h].rarity];
    P.essence += e;
    P.obols += e;
    return TextFormat("Duplicate: +%d essence, +%d obols", e, e);
}

static void applyReward(const Reward& r) {
    switch (r.type) {
        case RW_OBOLS: P.obols += r.amount; break;
        case RW_ESSENCE: P.essence += r.amount; break;
        case RW_ICHOR: P.ichor += r.amount; break;
        case RW_CASE: P.freeCases += r.amount; break;
        default: giveHero(r.amount); break;
    }
}

// Odds are shown in the shop. Legendary is 0.03% in both cases.
static int rollCase(bool abyssal) {
    double r = (double)GetRandomValue(0, 999999) / 10000.0;
    double common = abyssal ? 0.0 : 60.0, rare = abyssal ? 55.0 : 30.0;
    double epic = abyssal ? 34.0 : 8.47, mythic = abyssal ? 10.97 : 1.5;
    int rar;
    if (r < common) rar = R_COMMON;
    else if (r < common + rare) rar = R_RARE;
    else if (r < common + rare + epic) rar = R_EPIC;
    else if (r < common + rare + epic + mythic) rar = R_MYTHIC;
    else rar = R_LEGENDARY;
    std::vector<int> pool;
    for (int i = 0; i < NUM_HEROES; i++)
        if ((int)HEROES[i].rarity == rar) pool.push_back(i);
    return pool[(size_t)GetRandomValue(0, (int)pool.size() - 1)];
}

static void startCase(bool abyssal) {
    caseHero = rollCase(abyssal);
    caseMsg = giveHero(caseHero);
    spinT = 0.0f;
    saveProfile();
    state = ST_CASE;
}

// ---------------------------------------------------------------- combat
static void killBrawler(int t, int attacker) {
    Brawler& v = bs[t];
    v.alive = false;
    v.respawn = 4.0f;
    if (mode == M_SHOWDOWN) {
        int drop = 2 + v.cubes;
        for (int k = 0; k < drop; k++) {
            Vector2 p = Vector2Add(v.pos, {frand(-50, 50), frand(-50, 50)});
            resolveWalls(p, 12);
            cubesPos.push_back(p);
        }
    }
    if (attacker >= 0 && attacker != t) {
        bs[attacker].kills++;
        if (!bs[attacker].isPlayer) { bs[attacker].emote = GetRandomValue(0, 7); bs[attacker].emoteT = 1.8f; }
    }
    if (v.isPlayer && mode == M_SHOWDOWN) playerRank = aliveCount() + 1;
}

static void hurt(int t, float dmg, int attacker) {
    Brawler& v = bs[t];
    if (!v.alive || v.dash > 0) return;
    if (v.shield > 0) dmg *= 0.3f;
    v.hp -= dmg;
    v.flash = 0.12f;
    if (attacker >= 0 && attacker != t) {
        Brawler& a = bs[attacker];
        a.superCh = fminf(1.0f, a.superCh + dmg / 3500.0f);
    }
    if (v.hp <= 0) killBrawler(t, attacker);
}

static void spawnBlast(int owner, Vector2 at, float radius, float dmg, Color col) {
    Proj p;
    p.pos = at;
    p.vel = {0, 0};
    p.dmg = dmg;
    p.life = 0.3f;
    p.radius = radius;
    p.owner = owner;
    p.pierce = true;
    p.col = col;
    ps.push_back(p);
}

static void fire(int i) {
    Brawler& b = bs[i];
    const HeroDef& h = HEROES[b.hero];
    float mult = dmgMult(b);
    float base = atan2f(b.aim.y, b.aim.x);
    for (int k = 0; k < h.pellets; k++) {
        float off = 0.0f;
        if (h.pellets > 1) off = (((float)k / (float)(h.pellets - 1)) - 0.5f) * h.spread;
        if (h.pellets > 3) off += frand(-0.06f, 0.06f);
        float a = base + off;
        Proj p;
        p.vel = {cosf(a) * h.projSpeed, sinf(a) * h.projSpeed};
        p.pos = Vector2Add(b.pos, {cosf(a) * b.radius, sinf(a) * b.radius});
        p.dmg = h.dmg * mult;
        p.life = h.range / h.projSpeed;
        p.radius = h.radius;
        p.owner = i;
        p.pierce = h.pierce;
        p.col = h.color;
        p.lifesteal = h.lifesteal;
        p.slow = h.slow;
        ps.push_back(p);
    }
    b.ammo -= 1.0f;
    b.shotCd = 0.22f;
    b.reveal = 1.0f;
    b.stealth = 0.0f;
}

static void radial(int i, int n, float speed, float life, float radius, float dmg, Color col) {
    for (int k = 0; k < n; k++) {
        float a = (float)k * (2.0f * PI / (float)n);
        Proj p;
        p.vel = {cosf(a) * speed, sinf(a) * speed};
        p.pos = bs[i].pos;
        p.dmg = dmg;
        p.life = life;
        p.radius = radius;
        p.owner = i;
        p.col = col;
        ps.push_back(p);
    }
}

static void useSuper(int i) {
    Brawler& b = bs[i];
    const HeroDef& h = HEROES[b.hero];
    float mult = dmgMult(b);
    float base = atan2f(b.aim.y, b.aim.x);
    b.superCh = 0.0f;
    b.reveal = 1.0f;
    switch (h.sup) {
        case S_NOVA: radial(i, 14, 520.0f, 0.85f, 14, 750.0f * mult, ORANGE); break;
        case S_ORBS: radial(i, 8, 200.0f, 2.6f, 16, 600.0f * mult, h.color); break;
        case S_DASH: b.dash = 0.45f; b.dashDir = b.aim; break;
        case S_SHADOW: {
            Vector2 np = Vector2Add(b.pos, Vector2Scale(b.aim, 330.0f));
            resolveWalls(np, b.radius);
            b.pos = np;
            b.stealth = 3.5f;
            b.reveal = 0.0f;
        } break;
        case S_HEAL: b.hp = fminf(b.maxHp, b.hp + b.maxHp * 0.35f); b.regen = 4.0f; break;
        case S_SHIELD: b.shield = 4.5f; break;
        case S_HASTE: b.haste = 4.0f; break;
        case S_DRAIN: b.drain = 4.0f; break;
        case S_RAGE: b.rage = 5.0f; break;
        case S_TRUMPET: {
            Proj p;
            p.vel = Vector2Scale(b.aim, 950.0f);
            p.pos = Vector2Add(b.pos, Vector2Scale(b.aim, b.radius));
            p.dmg = 2200.0f * mult;
            p.life = 1.1f;
            p.radius = 46;
            p.owner = i;
            p.pierce = true;
            p.col = SKYBLUE;
            ps.push_back(p);
        } break;
        case S_SMITE: {
            int best = -1;
            float bd = 600.0f;
            for (int j = 0; j < (int)bs.size(); j++) {
                if (!bs[j].alive || bs[j].team == b.team) continue;
                float d = Vector2Distance(b.pos, bs[j].pos);
                if (d < bd && canSee(b, bs[j], 600.0f)) { bd = d; best = j; }
            }
            Vector2 at = best >= 0 ? bs[best].pos : Vector2Add(b.pos, Vector2Scale(b.aim, 350.0f));
            spawnBlast(i, at, 75.0f, 1700.0f * mult, GOLD);
        } break;
        case S_METEOR: {
            Vector2 at = Vector2Add(b.pos, Vector2Scale(b.aim, 420.0f));
            at.x = Clamp(at.x, 0.0f, WORLD);
            at.y = Clamp(at.y, 0.0f, WORLD);
            spawnBlast(i, at, 110.0f, 1500.0f * mult, ORANGE);
        } break;
        case S_CHAINS: {
            for (int k = 0; k < 5; k++) {
                float a = base + ((float)k / 4.0f - 0.5f) * 1.0f;
                Proj p;
                p.vel = {cosf(a) * 650.0f, sinf(a) * 650.0f};
                p.pos = Vector2Add(b.pos, {cosf(a) * b.radius, sinf(a) * b.radius});
                p.dmg = 500.0f * mult;
                p.life = 0.65f;
                p.radius = 12;
                p.owner = i;
                p.pierce = true;
                p.slow = 2.0f;
                p.col = h.color;
                ps.push_back(p);
            }
        } break;
        case S_BARRAGE: {
            for (int k = 0; k < 12; k++) {
                float a = base + frand(-0.45f, 0.45f);
                Proj p;
                p.vel = {cosf(a) * 800.0f, sinf(a) * 800.0f};
                p.pos = Vector2Add(b.pos, {cosf(a) * b.radius, sinf(a) * b.radius});
                p.dmg = 420.0f * mult;
                p.life = 0.6f;
                p.radius = 9;
                p.owner = i;
                p.col = h.color;
                ps.push_back(p);
            }
        } break;
    }
}

// ---------------------------------------------------------------- map and match setup
static void buildMapShowdown() {
    walls.clear(); bushes.clear(); cubesPos.clear();
    for (int i = 0; i < 46; i++) {
        float w = frand(70, 170), h = frand(70, 170);
        Rectangle r = {frand(100, WORLD - 270), frand(100, WORLD - 270), w, h};
        if (Vector2Distance(rectCenter(r), CENTER) < 160.0f) continue;
        walls.push_back(r);
    }
    for (int i = 0; i < 34; i++) {
        float w = frand(120, 260), h = frand(120, 260);
        bushes.push_back({frand(80, WORLD - 300), frand(80, WORLD - 300), w, h});
    }
    for (int i = 0; i < 40; i++) {
        Vector2 p;
        int tries = 0;
        do {
            p = {frand(100, WORLD - 100), frand(100, WORLD - 100)};
            tries++;
        } while (tries < 50 && blockedPoint(p, 20));
        cubesPos.push_back(p);
    }
}

static void buildMapTeam() {
    walls.clear(); bushes.clear(); cubesPos.clear();
    for (int i = 0; i < 24; i++) {
        float w = frand(70, 170), h = frand(70, 170);
        Rectangle r = {frand(500, 1130), frand(100, WORLD - 270), w, h};
        walls.push_back(r);
        walls.push_back({WORLD - r.x - r.width, r.y, r.width, r.height});
    }
    for (int i = 0; i < 16; i++) {
        float w = frand(120, 240), h = frand(120, 240);
        Rectangle r = {frand(350, 1100), frand(80, WORLD - 300), w, h};
        bushes.push_back(r);
        bushes.push_back({WORLD - r.x - r.width, r.y, r.width, r.height});
    }
    safeRect[0] = {60, 1140, 70, 120};
    safeRect[1] = {WORLD - 130, 1140, 70, 120};
}

static Vector2 spawnPos(int idx, int team) {
    if (mode == M_SHOWDOWN) {
        float a = (float)idx * (2.0f * PI / 8.0f);
        return Vector2Add(CENTER, {cosf(a) * 950.0f, sinf(a) * 950.0f});
    }
    float y = 900.0f + (float)(idx % 3) * 300.0f;
    return {team == 0 ? 260.0f : WORLD - 260.0f, y};
}

static int botLevel() {
    return std::max(1, std::min(11, 1 + P.souls / 4000 + GetRandomValue(0, 3)));
}

static void resetBrawler(int i, bool full) {
    Brawler& b = bs[i];
    const HeroDef& h = HEROES[b.hero];
    b.pos = spawnPos(i, b.team);
    b.vel = {0, 0};
    b.cubes = 0;
    b.maxHp = h.hp * lvlMult(b.level);
    b.hp = b.maxHp;
    b.ammo = 3.0f;
    b.alive = true;
    b.shotCd = b.shield = b.dash = b.stealth = b.reveal = b.flash = b.regen = 0;
    b.gadgetCd = b.gadgetActive = 0;
    if (full) b.gadgetCharges = 2;
    b.slow = b.haste = b.drain = b.rage = b.emoteT = b.dashHitCd = 0;
    if (full) b.superCh = 0;
    if (mode == M_SHOWDOWN) b.aim = Vector2Normalize(Vector2Subtract(CENTER, b.pos));
    else b.aim = {b.team == 0 ? 1.0f : -1.0f, 0.0f};
}

static void clearSpawnWalls() {
    for (const Brawler& b : bs) {
        Vector2 sp = b.pos;
        walls.erase(std::remove_if(walls.begin(), walls.end(),
                    [sp](const Rectangle& w) { return circleRect(sp, 80.0f, w, nullptr); }), walls.end());
    }
    if (mode == M_HEIST) {
        for (int t = 0; t < 2; t++) {
            Rectangle s = safeRect[t];
            Rectangle big = {s.x - 90, s.y - 90, s.width + 180, s.height + 180};
            walls.erase(std::remove_if(walls.begin(), walls.end(),
                        [big](const Rectangle& w) { return CheckCollisionRecs(w, big); }), walls.end());
        }
    }
}

static void startMatch(int hero, Mode m) {
    mode = m;
    ps.clear();
    bs.clear();
    matchTime = 0.0f;
    roundWins[0] = roundWins[1] = 0;
    roundNum = 1;
    endTimer = -1.0f;
    playerWon = false;
    playerRank = 0;
    matchRewarded = false;
    if (mode == M_SHOWDOWN) buildMapShowdown();
    else buildMapTeam();
    int n = (mode == M_SHOWDOWN) ? 8 : 6;
    for (int i = 0; i < n; i++) {
        Brawler b;
        b.team = (mode == M_SHOWDOWN) ? i : i / 3;
        b.isPlayer = (i == 0);
        b.hero = b.isPlayer ? hero : GetRandomValue(0, NUM_HEROES - 1);
        b.level = b.isPlayer ? P.level[hero] : botLevel();
        b.name = b.isPlayer ? P.nick : std::string(HEROES[b.hero].name);
        b.aiTimer = frand(0.0f, 2.0f);
        bs.push_back(b);
        resetBrawler((int)bs.size() - 1, true);
    }
    safeHp[0] = safeHp[1] = SAFE_MAX;
    zoneR = (mode == M_HEIST) ? 99999.0f : 1700.0f;
    clearSpawnWalls();
    camTarget = bs[0].pos;
    state = ST_PLAY;
}

static void startRound() {
    ps.clear();
    matchTime = 0.0f;
    endTimer = -1.0f;
    zoneR = 1700.0f;
    roundNum++;
    for (int i = 0; i < (int)bs.size(); i++) resetBrawler(i, true);
}

// ---------------------------------------------------------------- bot AI (aim prediction, dodging, objectives)
static void runAI(int i, float dt, Vector2& mv) {
    Brawler& b = bs[i];
    const HeroDef& h = HEROES[b.hero];
    b.aiTimer -= dt;

    int tgt = -1;
    float bd = 1e9f;
    for (int j = 0; j < (int)bs.size(); j++) {
        if (j == i || !bs[j].alive || bs[j].team == b.team) continue;
        if (!canSee(b, bs[j], 740.0f)) continue;
        float d = Vector2Distance(b.pos, bs[j].pos);
        if (d < bd) { bd = d; tgt = j; }
    }

    float dc = Vector2Distance(b.pos, CENTER);
    bool fleeZone = zoneR < 5000.0f && dc > zoneR - 150.0f;
    bool weak = b.hp < b.maxHp * 0.3f;

    Vector2 dodge = {0, 0};
    for (const Proj& p : ps) {
        if (bs[p.owner].team == b.team) continue;
        Vector2 rel = Vector2Subtract(b.pos, p.pos);
        float dd = Vector2Length(rel);
        if (dd > 170.0f || dd < 1.0f) continue;
        if (Vector2DotProduct(p.vel, rel) <= 0) continue;
        Vector2 pn = Vector2Normalize(p.vel);
        Vector2 perp = {-pn.y, pn.x};
        float sgn = Vector2DotProduct(perp, rel) >= 0 ? 1.0f : -1.0f;
        dodge = Vector2Add(dodge, Vector2Scale(perp, sgn));
    }

    if (tgt >= 0) {
        const Brawler& t = bs[tgt];
        float d = bd;
        Vector2 pred = Vector2Add(t.pos, Vector2Scale(t.vel, d / h.projSpeed * 0.9f));
        Vector2 dir = Vector2Normalize(Vector2Subtract(pred, b.pos));
        Vector2 dn = Vector2Normalize(Vector2Subtract(t.pos, b.pos));
        b.aim = Vector2Rotate(dir, frand(-0.03f, 0.03f));
        if (!fleeZone) {
            float pref = h.range * 0.65f;
            Vector2 m = {0, 0};
            if (weak) m = Vector2Scale(dn, -1.0f);
            else if (d > pref) m = dn;
            else if (d < pref * 0.5f) m = Vector2Scale(dn, -1.0f);
            if (b.aiTimer <= 0) {
                b.strafe = GetRandomValue(0, 1) ? 1.0f : -1.0f;
                b.aiTimer = frand(0.5f, 1.4f);
            }
            Vector2 perp = {-dn.y, dn.x};
            m = Vector2Add(m, Vector2Scale(perp, 0.7f * b.strafe));
            mv = m;
        }
        mv = Vector2Add(mv, Vector2Scale(dodge, 1.3f));
        if (d < h.range * 0.97f && b.ammo >= 1.0f && b.shotCd <= 0 && b.dash <= 0) {
            if (GetRandomValue(0, 100) < 35) fire(i);
        }
        if (b.superCh >= 1.0f) {
            bool use = false;
            switch (h.sup) {
                case S_NOVA: use = d < 380; break;
                case S_DASH: use = d < 300 && d > 80; break;
                case S_SHADOW: use = d < 250 || weak; break;
                case S_HEAL: use = b.hp < b.maxHp * 0.55f; break;
                case S_SHIELD: use = d < 380; break;
                case S_TRUMPET: use = d < 780; break;
                case S_SMITE: use = d < 550; break;
                case S_METEOR: use = d < 450 && d > 140; break;
                case S_ORBS: use = d < 320; break;
                case S_HASTE: use = d < 520; break;
                case S_DRAIN: use = d < 420; break;
                case S_CHAINS: use = d < 430; break;
                case S_RAGE: use = d < 450; break;
                case S_BARRAGE: use = d < 520; break;
            }
            if (use) useSuper(i);
        }
    } else if (!fleeZone) {
        if (mode == M_HEIST) {
            int et = 1 - b.team;
            Vector2 sc = rectCenter(safeRect[et]);
            Vector2 oc = rectCenter(safeRect[b.team]);
            bool defender = (i % 3 == 2);
            if (defender) {
                if (Vector2Distance(b.pos, oc) > 350.0f) mv = Vector2Normalize(Vector2Subtract(oc, b.pos));
                b.aim = Vector2Normalize(Vector2Subtract(CENTER, b.pos));
            } else {
                float d = Vector2Distance(b.pos, sc);
                Vector2 dir = Vector2Normalize(Vector2Subtract(sc, b.pos));
                b.aim = dir;
                if (d > h.range * 0.85f) mv = dir;
                else if (b.ammo >= 1.0f && b.shotCd <= 0 && b.dash <= 0) fire(i);
            }
            mv = Vector2Add(mv, Vector2Scale(dodge, 1.3f));
        } else {
            int best = -1;
            float bdc = 700.0f;
            for (int c = 0; c < (int)cubesPos.size(); c++) {
                float d = Vector2Distance(b.pos, cubesPos[c]);
                if (d < bdc) { bdc = d; best = c; }
            }
            if (best >= 0) {
                mv = Vector2Normalize(Vector2Subtract(cubesPos[best], b.pos));
            } else {
                if (b.aiTimer <= 0 || Vector2Distance(b.pos, b.goal) < 60.0f) {
                    b.goal = {CENTER.x + frand(-zoneR * 0.7f, zoneR * 0.7f), CENTER.y + frand(-zoneR * 0.7f, zoneR * 0.7f)};
                    b.goal.x = Clamp(b.goal.x, 80.0f, WORLD - 80.0f);
                    b.goal.y = Clamp(b.goal.y, 80.0f, WORLD - 80.0f);
                    b.aiTimer = frand(2.0f, 4.0f);
                }
                mv = Vector2Normalize(Vector2Subtract(b.goal, b.pos));
            }
            mv = Vector2Add(mv, Vector2Scale(dodge, 1.3f));
            if (Vector2Length(mv) > 0.01f) b.aim = Vector2Normalize(mv);
        }
        if (b.superCh >= 1.0f && h.sup == S_HEAL && b.hp < b.maxHp * 0.55f) useSuper(i);
    }
    if (fleeZone) mv = Vector2Normalize(Vector2Subtract(CENTER, b.pos));
}


// Character-archetype gadget pass. Every hero gets two activations per match;
// the effect is selected from the hero's combat identity and SuperType.
static void useGadget(int i) {
    if (i < 0 || i >= (int)bs.size()) return;
    Brawler& b = bs[i];
    if (!b.alive || b.gadgetCharges <= 0) return;
    const HeroDef& h = HEROES[b.hero];
    const float mult = dmgMult(b);
    b.gadgetCharges--;
    b.gadgetActive = 0.65f;
    b.reveal = 0.8f;

    switch (h.sup) {
        case S_HEAL:
            for (Brawler& ally : bs) if (ally.alive && ally.team == b.team && Vector2Distance(ally.pos, b.pos) <= 210.0f)
                ally.hp = fminf(ally.maxHp, ally.hp + ally.maxHp * 0.18f);
            b.regen = fmaxf(b.regen, 2.0f);
            break;
        case S_SHIELD:
        case S_TRUMPET:
            for (Brawler& ally : bs) if (ally.alive && ally.team == b.team && Vector2Distance(ally.pos, b.pos) <= 190.0f)
                ally.shield = fmaxf(ally.shield, 2.0f);
            break;
        case S_DASH:
            b.dash = fmaxf(b.dash, 0.32f);
            b.dashDir = b.aim;
            b.shield = fmaxf(b.shield, 0.7f);
            break;
        case S_SHADOW:
            b.stealth = 1.8f;
            b.reveal = 0.0f;
            b.pos = Vector2Add(b.pos, Vector2Scale(b.aim, 150.0f));
            resolveWalls(b.pos, b.radius);
            break;
        case S_HASTE:
            b.haste = fmaxf(b.haste, 2.5f);
            b.ammo = fminf(3.0f, b.ammo + 1.0f);
            break;
        case S_DRAIN:
            b.drain = fmaxf(b.drain, 2.5f);
            b.shield = fmaxf(b.shield, 0.8f);
            break;
        case S_CHAINS:
        case S_ORBS:
            for (int j = 0; j < (int)bs.size(); ++j) if (j != i && bs[j].alive && bs[j].team != b.team && Vector2Distance(bs[j].pos, b.pos) <= 230.0f)
                bs[j].slow = fmaxf(bs[j].slow, 1.25f);
            spawnBlast(i, Vector2Add(b.pos, Vector2Scale(b.aim, 120.0f)), 105.0f, 420.0f * mult, h.color);
            break;
        case S_METEOR:
        case S_SMITE:
            spawnBlast(i, Vector2Add(b.pos, Vector2Scale(b.aim, 190.0f)), 115.0f, 650.0f * mult, h.color);
            break;
        case S_NOVA:
        case S_BARRAGE:
            radial(i, 8, 420.0f, 0.45f, 10.0f, 360.0f * mult, h.color);
            break;
        case S_RAGE:
            b.rage = fmaxf(b.rage, 2.0f);
            break;
    }
}

// ---------------------------------------------------------------- Android touch controls
static void updateTouchControls() {
    touchMove = {0, 0}; touchAim = {0, 0};
    touchMoveActive = false; touchAimActive = false;
    bool superDown = false, gadgetDown = false;
    const Rectangle gadgetRect = {SW - 280.0f, SH - 145.0f, 92.0f, 92.0f};
    const Rectangle superRect = {SW - 150.0f, SH - 190.0f, 118.0f, 112.0f};
    const int count = GetTouchPointCount();
    for (int i = 0; i < count; ++i) {
        int id = GetTouchPointId(i);
        Vector2 p = GetTouchPosition(i);
        // A finger that already owns a stick keeps it, even over a button.
        if (id != touchMoveId && id != touchAimId) {
            if (CheckCollisionPointRec(p, gadgetRect)) { gadgetDown = true; continue; }
            if (CheckCollisionPointRec(p, superRect)) { superDown = true; continue; }
            if (p.x < SW * 0.48f) { if (touchMoveId < 0) touchMoveId = id; }
            else if (touchAimId < 0) touchAimId = id;
        }
        if (id == touchMoveId || id == touchAimId) {
            bool isMove = (id == touchMoveId);
            Vector2 d = Vector2Subtract(p, isMove ? touchMoveOrigin : touchAimOrigin);
            float len = Vector2Length(d);
            Vector2 v = {0, 0};
            if (len > 5.0f) v = Vector2Scale(Vector2Normalize(d), fminf(1.0f, len / TOUCH_STICK_RADIUS));
            if (isMove) { touchMove = v; touchMoveActive = true; }
            else { touchAim = v; touchAimActive = true; }
        }
    }
    if (!touchMoveActive) touchMoveId = -1;
    if (!touchAimActive) touchAimId = -1;
    touchSuperPressed = superDown && !touchSuperHeld;
    touchGadgetPressed = gadgetDown && !touchGadgetHeld;
    touchSuperHeld = superDown;
    touchGadgetHeld = gadgetDown;
}

static void drawTouchControls() {
    if (!IsWindowReady()) return;
    Vector2 ml = Vector2Add(touchMoveOrigin, Vector2Scale(touchMove, TOUCH_STICK_RADIUS));
    Vector2 ar = Vector2Add(touchAimOrigin, Vector2Scale(touchAim, TOUCH_STICK_RADIUS));
    DrawCircleV(touchMoveOrigin, TOUCH_STICK_RADIUS, Fade(Color{90, 110, 145, 255}, touchMoveActive ? 0.30f : 0.16f));
    DrawCircleLines((int)touchMoveOrigin.x, (int)touchMoveOrigin.y, TOUCH_STICK_RADIUS, Fade(WHITE, 0.42f));
    DrawCircleV(ml, 30, Fade(WHITE, touchMoveActive ? 0.55f : 0.24f));
    DrawCircleV(touchAimOrigin, TOUCH_STICK_RADIUS, Fade(Color{170, 90, 75, 255}, touchAimActive ? 0.28f : 0.12f));
    DrawCircleLines((int)touchAimOrigin.x, (int)touchAimOrigin.y, TOUCH_STICK_RADIUS, Fade(WHITE, 0.36f));
    DrawCircleV(ar, 26, Fade(WHITE, touchAimActive ? 0.52f : 0.20f));
    Rectangle gr = {SW - 280.0f, SH - 145.0f, 92.0f, 92.0f};
    DrawCircleV({gr.x + gr.width/2, gr.y + gr.height/2}, 38, Fade(SKYBLUE, touchGadgetHeld ? 0.82f : 0.36f));
    DrawCircleLines((int)(gr.x + gr.width/2), (int)(gr.y + gr.height/2), 38, SKYBLUE);
    DrawText("GADGET", (int)gr.x + 8, (int)gr.y + 34, 14, BLACK);
    Rectangle sr = {SW - 150.0f, SH - 190.0f, 118.0f, 112.0f};
    DrawCircleV({sr.x + sr.width/2, sr.y + sr.height/2}, 48, Fade(GOLD, touchSuperHeld ? 0.82f : 0.36f));
    DrawCircleLines((int)(sr.x + sr.width/2), (int)(sr.y + sr.height/2), 48, GOLD);
    DrawText("SUPER", (int)sr.x + 24, (int)sr.y + 43, 20, BLACK);
    DrawText("MOVE", 76, 672, 16, Fade(WHITE, 0.65f));
    DrawText("AIM / FIRE", SW - 225, 672, 16, Fade(WHITE, 0.65f));
}

// ---------------------------------------------------------------- match update
static void updateGame(float dt, Camera2D cam) {
    matchTime += dt;
    if (mode == M_SHOWDOWN) {
        if (matchTime > 20.0f) zoneR = fmaxf(220.0f, zoneR - 24.0f * dt);
    } else if (mode == M_KNOCKOUT) {
        if (matchTime > 35.0f) zoneR = fmaxf(260.0f, zoneR - 70.0f * dt);
    }

    for (int i = 0; i < (int)bs.size(); i++) {
        Brawler& b = bs[i];
        if (!b.alive) {
            if (mode == M_HEIST && endTimer < 0) {
                b.respawn -= dt;
                if (b.respawn <= 0) resetBrawler(i, false);
            }
            continue;
        }
        const HeroDef& h = HEROES[b.hero];
        float mult = dmgMult(b);

        b.shotCd = fmaxf(0, b.shotCd - dt);
        b.shield = fmaxf(0, b.shield - dt);
        b.stealth = fmaxf(0, b.stealth - dt);
        b.reveal = fmaxf(0, b.reveal - dt);
        b.flash = fmaxf(0, b.flash - dt);
        b.gadgetCd = fmaxf(0.0f, b.gadgetCd - dt);
        b.gadgetActive = fmaxf(0.0f, b.gadgetActive - dt);
        b.dashHitCd = fmaxf(0, b.dashHitCd - dt);
        b.slow = fmaxf(0, b.slow - dt);
        b.haste = fmaxf(0, b.haste - dt);
        b.drain = fmaxf(0, b.drain - dt);
        b.rage = fmaxf(0, b.rage - dt);
        b.emoteT = fmaxf(0, b.emoteT - dt);
        if (b.ammo < 3.0f) b.ammo = fminf(3.0f, b.ammo + dt / h.reload * (b.haste > 0 ? 2.0f : 1.0f));
        if (b.regen > 0) {
            b.regen -= dt;
            b.hp = fminf(b.maxHp, b.hp + b.maxHp * 0.06f * dt);
        }
        if (b.dash > 0) b.dash -= dt;

        if (zoneR < 5000.0f && Vector2Distance(b.pos, CENTER) > zoneR) {
            hurt(i, 350.0f * dt, -1);
            if (!b.alive) continue;
        }

        Vector2 mv = {0, 0};
        if (b.isPlayer) {
            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) mv.y -= 1;
            if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) mv.y += 1;
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) mv.x -= 1;
            if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) mv.x += 1;
            mv = Vector2Add(mv, Vector2Scale(touchMove, (float)GS.joystickSensitivity / 100.0f));
#ifndef PLATFORM_ANDROID
            Vector2 mw = GetScreenToWorld2D(GetMousePosition(), cam);
            Vector2 d = Vector2Subtract(mw, b.pos);
            if (touchAimActive && Vector2Length(touchAim) > 0.12f) b.aim = Vector2Normalize(touchAim);
            else if (Vector2Length(d) > 1.0f && !IsWindowMinimized()) b.aim = Vector2Normalize(d);
#else
            if (touchAimActive && Vector2Length(touchAim) > 0.12f) b.aim = Vector2Normalize(touchAim);
            else if (Vector2Length(mv) > 0.1f) b.aim = Vector2Normalize(mv);
#endif
            bool fireHeld = (touchAimActive && Vector2Length(touchAim) > 0.12f);
#ifndef PLATFORM_ANDROID
            fireHeld = fireHeld || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
#endif
            if (fireHeld && b.ammo >= 1.0f && b.shotCd <= 0 && b.dash <= 0) fire(i);
            if ((IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || touchSuperPressed) && b.superCh >= 1.0f) useSuper(i);
            if (IsKeyPressed(KEY_LEFT_SHIFT) || touchGadgetPressed) useGadget(i);
            static const int EMOTE_KEYS[4] = {KEY_Z, KEY_X, KEY_C, KEY_V};
            static const int EMOTE_SET[4] = {0, 1, 4, 7};
            for (int k = 0; k < 4; k++)
                if (IsKeyPressed(EMOTE_KEYS[k])) { b.emote = EMOTE_SET[k]; b.emoteT = 2.0f; }
        } else {
            runAI(i, dt, mv);
        }

        Vector2 oldPos = b.pos;
        Vector2 vel;
        if (b.dash > 0) {
            vel = Vector2Scale(b.dashDir, 720.0f);
        } else {
            float sp = h.speed * (b.slow > 0 ? 0.55f : 1.0f) * (b.haste > 0 ? 1.6f : 1.0f);
            vel = Vector2Scale(Vector2Normalize(mv), sp);
        }
        b.pos = Vector2Add(b.pos, Vector2Scale(vel, dt));
        resolveWalls(b.pos, b.radius);

        if (b.dash > 0) {
            for (int j = 0; j < (int)bs.size(); j++) {
                if (j == i || !bs[j].alive || bs[j].team == b.team) continue;
                if (bs[j].dashHitCd > 0) continue;
                if (Vector2Distance(b.pos, bs[j].pos) < b.radius + bs[j].radius + 6.0f) {
                    hurt(j, 900.0f * mult, i);
                    bs[j].dashHitCd = 0.6f;
                }
            }
        } else {
            for (int j = 0; j < (int)bs.size(); j++) {
                if (j == i || !bs[j].alive) continue;
                float d = Vector2Distance(b.pos, bs[j].pos);
                float minD = b.radius + bs[j].radius;
                if (d < minD && d > 0.01f) {
                    Vector2 push = Vector2Scale(Vector2Normalize(Vector2Subtract(b.pos, bs[j].pos)), (minD - d) * 0.5f);
                    b.pos = Vector2Add(b.pos, push);
                }
            }
            resolveWalls(b.pos, b.radius);
        }
        if (dt > 0) b.vel = Vector2Scale(Vector2Subtract(b.pos, oldPos), 1.0f / dt);

        for (int c = (int)cubesPos.size() - 1; c >= 0; c--) {
            if (Vector2Distance(b.pos, cubesPos[c]) < b.radius + 14.0f) {
                b.cubes++;
                b.maxHp += h.hp * lvlMult(b.level) * 0.1f;
                b.hp += h.hp * lvlMult(b.level) * 0.1f;
                cubesPos.erase(cubesPos.begin() + c);
            }
        }
    }

    // projectiles
    for (Proj& p : ps) {
        p.pos = Vector2Add(p.pos, Vector2Scale(p.vel, dt));
        p.life -= dt;
        if (p.life <= 0) continue;
        for (const Rectangle& w : walls) {
            if (p.vel.x == 0 && p.vel.y == 0) break;   // blasts ignore walls
            if (circleRect(p.pos, p.radius, w, nullptr)) { p.life = 0; break; }
        }
        if (p.life <= 0) continue;
        for (int j = 0; j < (int)bs.size(); j++) {
            if (!bs[j].alive || bs[j].team == bs[p.owner].team) continue;
            if (std::find(p.hit.begin(), p.hit.end(), j) != p.hit.end()) continue;
            if (CheckCollisionCircles(p.pos, p.radius, bs[j].pos, bs[j].radius)) {
                float dmg = p.dmg;
                hurt(j, dmg, p.owner);
                if (p.slow > 0) bs[j].slow = fmaxf(bs[j].slow, p.slow);
                Brawler& o = bs[p.owner];
                float ls = p.lifesteal;
                if (o.drain > 0) ls = fmaxf(ls, 0.6f);
                if (ls > 0 && o.alive) o.hp = fminf(o.maxHp, o.hp + dmg * ls);
                o.reveal = 1.0f;
                if (!p.pierce) { p.life = 0; break; }
                p.hit.push_back(j);
            }
        }
        if (mode == M_HEIST && p.life > 0) {
            int et = 1 - bs[p.owner].team;
            if (safeHp[et] > 0 && CheckCollisionCircleRec(p.pos, p.radius, safeRect[et])) {
                safeHp[et] = fmaxf(0.0f, safeHp[et] - p.dmg);
                Brawler& o = bs[p.owner];
                o.superCh = fminf(1.0f, o.superCh + p.dmg / 3500.0f);
                p.life = 0;
            }
        }
    }
    ps.erase(std::remove_if(ps.begin(), ps.end(), [](const Proj& p) { return p.life <= 0; }), ps.end());

    // end of match / round
    if (mode == M_SHOWDOWN) {
        if (endTimer < 0) {
            if (!bs[0].alive) endTimer = 2.0f;
            else if (aliveCount() <= 1) { playerRank = 1; playerWon = true; endTimer = 1.5f; }
        } else {
            endTimer -= dt;
            if (endTimer <= 0) state = ST_OVER;
        }
    } else if (mode == M_KNOCKOUT) {
        if (endTimer < 0) {
            int a0 = aliveTeam(0), a1 = aliveTeam(1);
            if (a0 == 0 || a1 == 0) {
                if (a0 > 0) roundWins[0]++;
                else if (a1 > 0) roundWins[1]++;
                endTimer = 2.0f;
            }
        } else {
            endTimer -= dt;
            if (endTimer <= 0) {
                if (roundWins[0] >= 2 || roundWins[1] >= 2) { playerWon = roundWins[0] >= 2; state = ST_OVER; }
                else startRound();
            }
        }
    } else {
        if (endTimer < 0) {
            if (safeHp[0] <= 0 || safeHp[1] <= 0 || matchTime >= HEIST_LIMIT) {
                int w;
                if (safeHp[0] <= 0) w = 1;
                else if (safeHp[1] <= 0) w = 0;
                else w = safeHp[0] > safeHp[1] ? 0 : (safeHp[1] > safeHp[0] ? 1 : -1);
                playerWon = (w == 0);
                endTimer = 2.0f;
            }
        } else {
            endTimer -= dt;
            if (endTimer <= 0) state = ST_OVER;
        }
    }
}

static void finishMatch() {
    const Brawler& p = bs[0];
    if (mode == M_SHOWDOWN) {
        static const int tbl[8] = {10, 8, 6, 4, 2, 0, -2, -4};
        int rk = std::max(1, std::min(8, playerRank));
        rewSouls = tbl[rk - 1];
        rewObols = (9 - rk) * 5 + p.kills * 5;
        rewEss = p.kills * 2 + (rk <= 3 ? 3 : 0);
        rewXp = 30 + p.kills * 10 + (8 - rk) * 5;
    } else {
        rewSouls = playerWon ? 8 : -4;
        rewObols = 10 + p.kills * 4 + (playerWon ? 25 : 0);
        rewEss = p.kills * 2 + (playerWon ? 4 : 1);
        rewXp = 40 + p.kills * 10 + (playerWon ? 30 : 0);
    }
    int before = P.souls;
    P.souls = std::max(0, P.souls + rewSouls);
    rewSouls = P.souls - before;
    P.obols += rewObols;
    P.essence += rewEss;
    P.passXp = std::min(3000, P.passXp + rewXp);
    saveProfile();
    matchRewarded = true;
}

// ---------------------------------------------------------------- match drawing
static void drawBrawler(int i) {
    const Brawler& b = bs[i];
    const HeroDef& h = HEROES[b.hero];
    float alpha = 1.0f;
    if (b.isPlayer && (inBush(b.pos) || b.stealth > 0)) alpha = 0.55f;
    float x = b.pos.x, y = b.pos.y, r = b.radius;

    DrawEllipse((int)x, (int)(y + r * 0.8f), r, r * 0.4f, Fade(BLACK, 0.35f * alpha));
    if (mode != M_SHOWDOWN) {
        Color tc = (b.team == bs[0].team) ? Color{80, 160, 255, 255} : Color{255, 90, 90, 255};
        DrawCircleLines((int)x, (int)y, r + 4, Fade(tc, alpha));
        DrawCircleLines((int)x, (int)y, r + 5, Fade(tc, alpha));
    }
    drawHeroIcon(b.pos, r, b.hero, b.aim, alpha, b.flash > 0);

    if (b.shield > 0) {
        DrawCircleV(b.pos, r + 8, Fade(GOLD, 0.25f));
        DrawCircleLines((int)x, (int)y, r + 8, GOLD);
    }
    if (b.dash > 0) DrawCircleLines((int)x, (int)y, r + 10, Fade(WHITE, 0.8f));
    if (b.regen > 0) DrawCircleLines((int)x, (int)y, r + 6, Fade(GREEN, 0.8f));
    if (b.rage > 0) DrawCircleLines((int)x, (int)y, r + 6, Fade(RED, 0.9f));
    if (b.haste > 0) DrawCircleLines((int)x, (int)y, r + 6, Fade(SKYBLUE, 0.9f));
    if (b.slow > 0) DrawCircleLines((int)x, (int)y, r + 3, Fade(PURPLE, 0.9f));

    float bw = 56.0f, bx = x - bw / 2, by = y - r - 28;
    DrawRectangle((int)bx - 1, (int)by - 1, (int)bw + 2, 9, Fade(BLACK, 0.7f));
    float frac = Clamp(b.hp / b.maxHp, 0.0f, 1.0f);
    bool ally = (b.team == bs[0].team);
    Color hc = ally ? Color{80, 220, 90, 255} : Color{230, 70, 70, 255};
    DrawRectangle((int)bx, (int)by, (int)(bw * frac), 7, hc);
    int tw = MeasureText(b.name.c_str(), 14);
    DrawText(b.name.c_str(), (int)(x - tw / 2), (int)by - 16, 14, WHITE);
    if (b.cubes > 0) DrawText(TextFormat("+%d", b.cubes), (int)(bx + bw + 4), (int)by - 2, 14, Color{190, 120, 255, 255});
    if (b.emoteT > 0) {
        DrawCircleV({x, y - r - 62}, 22, Fade(WHITE, 0.85f));
        drawEmote(b.emote, {x, y - r - 62}, 18);
    }
    (void)h;
}

static void drawWorld() {
    DrawRectangle(0, 0, (int)WORLD, (int)WORLD, Color{44, 20, 30, 255});
    for (int g = 0; g <= (int)WORLD; g += 100) {
        DrawLine(g, 0, g, (int)WORLD, Color{58, 28, 40, 255});
        DrawLine(0, g, (int)WORLD, g, Color{58, 28, 40, 255});
    }
    DrawRectangleLinesEx({0, 0, WORLD, WORLD}, 8, Color{120, 20, 30, 255});

    if (zoneR < 5000.0f) {
        DrawRing(CENTER, zoneR, zoneR + 2500.0f, 0, 360, 160, Fade(Color{200, 0, 40, 255}, 0.35f));
        DrawCircleLines((int)CENTER.x, (int)CENTER.y, zoneR, Fade(ORANGE, 0.9f));
    }
    for (const Vector2& c : cubesPos) {
        DrawCircleV(c, 14, Fade(Color{150, 90, 255, 255}, 0.35f));
        DrawCircleV(c, 8, Color{190, 140, 255, 255});
        DrawCircleV(c, 3, WHITE);
    }
    for (const Rectangle& b : bushes) {
        DrawRectangleRounded(b, 0.3f, 6, Color{26, 92, 66, 255});
        DrawRectangleRoundedLinesEx(b, 0.3f, 6, 3.0f, Color{14, 55, 40, 255});
    }
    for (const Rectangle& w : walls) {
        DrawRectangleRec(w, Color{78, 62, 80, 255});
        DrawRectangleRec({w.x + 6, w.y + 6, w.width - 12, w.height - 12}, Color{96, 78, 98, 255});
        DrawRectangleLinesEx(w, 4, Color{22, 12, 26, 255});
    }
    if (mode == M_HEIST) {
        for (int t = 0; t < 2; t++) {
            Color sc = (t == 0) ? Color{80, 160, 255, 255} : Color{255, 90, 90, 255};
            if (safeHp[t] > 0) {
                DrawRectangleRec(safeRect[t], Fade(sc, 0.5f));
                DrawRectangleLinesEx(safeRect[t], 5, sc);
                DrawText("VAULT", (int)safeRect[t].x - 4, (int)safeRect[t].y + 50, 16, WHITE);
            } else {
                DrawRectangleRec(safeRect[t], Fade(BLACK, 0.5f));
            }
        }
    }
    for (const Proj& p : ps) {
        DrawCircleV(p.pos, p.radius * 1.6f, Fade(p.col, 0.30f));
        DrawCircleV(p.pos, p.radius, p.col);
        DrawCircleV(p.pos, p.radius * 0.45f, WHITE);
    }
    for (int i = 0; i < (int)bs.size(); i++) {
        if (!bs[i].alive) continue;
        if (i != 0 && bs[0].alive && !canSee(bs[0], bs[i], 99999.0f)) continue;
        drawBrawler(i);
    }
}

static void drawHUD() {
    const Brawler& p = bs[0];
    const HeroDef& h = HEROES[p.hero];

    if (mode == M_SHOWDOWN) {
        DrawText(TextFormat("ALIVE: %d", aliveCount()), 20, 16, 28, WHITE);
    } else {
        DrawText(TextFormat("ALLIES %d   ENEMIES %d", aliveTeam(0), aliveTeam(1)), 20, 16, 24, WHITE);
    }
    DrawText(TextFormat("KILLS: %d", p.kills), 20, 48, 22, Color{255, 200, 120, 255});
    int secs = (int)matchTime;
    DrawText(TextFormat("%02d:%02d", secs / 60, secs % 60), 20, 74, 22, LIGHTGRAY);
    DrawText("Z X C V: emotes", 20, 100, 16, GRAY);

    if (mode == M_KNOCKOUT) {
        const char* t = TextFormat("ROUND %d    %d : %d", roundNum, roundWins[0], roundWins[1]);
        DrawText(t, SW / 2 - MeasureText(t, 28) / 2, 14, 28, GOLD);
    } else if (mode == M_HEIST) {
        for (int t = 0; t < 2; t++) {
            float bx = SW / 2 - 260.0f + (float)t * 270.0f;
            DrawRectangle((int)bx - 2, 14, 254, 22, Fade(BLACK, 0.7f));
            Color sc = (t == 0) ? Color{80, 160, 255, 255} : Color{255, 90, 90, 255};
            DrawRectangle((int)bx, 16, (int)(250.0f * safeHp[t] / SAFE_MAX), 18, sc);
        }
        int left = std::max(0, (int)(HEIST_LIMIT - matchTime));
        const char* t = TextFormat("%d:%02d", left / 60, left % 60);
        DrawText(t, SW / 2 - MeasureText(t, 24) / 2, 42, 24, WHITE);
    }

    float size = 160.0f, x0 = SW - size - 20, y0 = 20, sc = size / WORLD;
    DrawRectangle((int)x0, (int)y0, (int)size, (int)size, Fade(BLACK, 0.55f));
    if (zoneR < 5000.0f)
        DrawCircleLines((int)(x0 + CENTER.x * sc), (int)(y0 + CENTER.y * sc), zoneR * sc, Fade(RED, 0.9f));
    if (mode == M_HEIST) {
        for (int t = 0; t < 2; t++)
            DrawRectangle((int)(x0 + safeRect[t].x * sc), (int)(y0 + safeRect[t].y * sc), 5, 8,
                          t == 0 ? Color{80, 160, 255, 255} : Color{255, 90, 90, 255});
    }
    for (int i = 0; i < (int)bs.size(); i++) {
        if (!bs[i].alive) continue;
        if (i != 0 && bs[0].alive && !canSee(bs[0], bs[i], 99999.0f)) continue;
        Color c = (i == 0) ? WHITE : (bs[i].team == p.team ? Color{80, 160, 255, 255} : Color{255, 80, 80, 255});
        DrawCircle((int)(x0 + bs[i].pos.x * sc), (int)(y0 + bs[i].pos.y * sc), i == 0 ? 4 : 3, c);
    }
    DrawRectangleLines((int)x0, (int)y0, (int)size, (int)size, WHITE);

    if (!p.alive) {
        if (mode == M_HEIST) {
            const char* t = TextFormat("RESPAWN IN %d", (int)ceilf(p.respawn));
            DrawText(t, SW / 2 - MeasureText(t, 40) / 2, SH / 2 - 20, 40, WHITE);
        }
        return;
    }

    float bx = SW / 2 - 200, by = SH - 70;
    DrawRectangle((int)bx - 2, (int)by - 2, 404, 28, Fade(BLACK, 0.7f));
    DrawRectangle((int)bx, (int)by, (int)(400 * Clamp(p.hp / p.maxHp, 0.0f, 1.0f)), 24, Color{80, 220, 90, 255});
    const char* ht = TextFormat("%d / %d", (int)p.hp, (int)p.maxHp);
    DrawText(ht, SW / 2 - MeasureText(ht, 20) / 2, (int)by + 2, 20, BLACK);
    for (int a = 0; a < 3; a++) {
        float fill = Clamp(p.ammo - (float)a, 0.0f, 1.0f);
        Rectangle r = {bx + (float)a * 136.0f, by - 18, 128, 10};
        DrawRectangleRec(r, Fade(BLACK, 0.7f));
        DrawRectangle((int)r.x, (int)r.y, (int)(r.width * fill), 10, Color{255, 170, 40, 255});
    }
    float sx = SW / 2 - 200, sy = SH - 36;
    DrawRectangle((int)sx - 2, (int)sy - 2, 404, 22, Fade(BLACK, 0.7f));
    bool ready = p.superCh >= 1.0f;
    DrawRectangle((int)sx, (int)sy, (int)(400 * p.superCh), 18, ready ? Color{255, 230, 80, 255} : Color{200, 60, 220, 255});
    const char* st = ready ? TextFormat("SUPER READY: %s  [SPACE / RMB]", h.supName) : "SUPER";
    DrawText(st, SW / 2 - MeasureText(st, 16) / 2, (int)sy + 1, 16, ready ? BLACK : WHITE);
    DrawText(TextFormat("GADGET CHARGES: %d / 2  [SHIFT]", p.gadgetCharges), SW - 330, SH - 42, 16, p.gadgetCharges > 0 ? SKYBLUE : GRAY);
}

// ---------------------------------------------------------------- network (friends and chat)
static bool kidMode() { return P.age < 13; }

static void connectServer() {
    std::string host = P.server;
    int port = 7777;
    size_t c = host.find(':');
    if (c != std::string::npos) { port = atoi(host.c_str() + c + 1); host = host.substr(0, c); }
    netStatus = "Connecting...";
    if (NetConnect(host.c_str(), port)) {
        netStatus = "Connected";
        NetSend(TextFormat("HELLO %d %s %d", P.id, P.nick.c_str(), kidMode() ? 1 : 0));
        saveProfile();
    } else {
        netStatus = "Connection failed";
    }
}

static void pollNet() {
    static bool wasConnected = false;
    char buf[1024];
    while (NetPoll(buf, (int)sizeof(buf))) {
        std::istringstream ss(buf);
        std::string cmd;
        ss >> cmd;
        if (cmd == "FRIEND") {
            int id = 0, on = 0;
            std::string nick;
            ss >> id >> nick >> on;
            bool found = false;
            for (Friend& f : friendsList)
                if (f.id == id) { f.nick = nick; f.online = (on == 1); found = true; }
            if (!found) friendsList.push_back({id, nick, on == 1});
            reqs.erase(std::remove_if(reqs.begin(), reqs.end(),
                       [id](const std::pair<int, std::string>& r) { return r.first == id; }), reqs.end());
        } else if (cmd == "REQ") {
            int id = 0;
            std::string nick;
            ss >> id >> nick;
            bool dup = false;
            for (auto& r : reqs) if (r.first == id) dup = true;
            if (!dup) reqs.push_back({id, nick});
        } else if (cmd == "PRES") {
            int id = 0, on = 0;
            ss >> id >> on;
            for (Friend& f : friendsList) if (f.id == id) f.online = (on == 1);
        } else if (cmd == "MSG") {
            int id = 0;
            ss >> id;
            std::string text;
            std::getline(ss, text);
            if (!text.empty() && text[0] == ' ') text.erase(0, 1);
            chats[id].push_back({false, text, -1});
        } else if (cmd == "EMO") {
            int id = 0, e = 0;
            ss >> id >> e;
            chats[id].push_back({false, "", std::max(0, std::min(7, e))});
        } else if (cmd == "ERR") {
            std::string text;
            std::getline(ss, text);
            netStatus = "Server: " + text;
        } else if (cmd == "OK") {
            netStatus = "Connected";
        }
    }
    if (wasConnected && !NetIsConnected()) {
        netStatus = "Disconnected";
        for (Friend& f : friendsList) f.online = false;
    }
    wasConnected = NetIsConnected();
}

// ---------------------------------------------------------------- screens
static void screenReg() {
    ClearBackground(Color{20, 8, 14, 255});
    const char* title = "WELCOME TO ABYSS ARENA";
    DrawText(title, SW / 2 - MeasureText(title, 48) / 2, 90, 48, Color{230, 70, 60, 255});
    DrawText("Nickname (3-12 letters, digits or _)", 440, 220, 22, LIGHTGRAY);
    bool e1 = TextField({440, 255, 400, 50}, regNick, 12, 2, 1, "Nickname");
    DrawText("Your age", 440, 330, 22, LIGHTGRAY);
    bool e2 = TextField({440, 365, 400, 50}, regAge, 2, 1, 2, "Age");
    DrawText("Your data stays on this device. Players under 13 have friends and chat turned off.",
             230, 440, 18, GRAY);
    if (!regMsg.empty()) DrawText(regMsg.c_str(), 440, 470, 20, Color{255, 120, 100, 255});
    if (Btn({490, 520, 300, 64}, "START", 30) || e1 || e2) {
        int age = atoi(regAge.c_str());
        if (regNick.size() < 3) regMsg = "Nickname must have at least 3 characters.";
        else if (age < 5 || age > 99) regMsg = "Please enter a real age (5-99).";
        else {
            initProfile();
            P.nick = regNick;
            P.age = age;
            P.id = GetRandomValue(100000, 999999);
            P.registered = true;
            saveProfile();
            state = ST_HOME;
        }
    }
}

static void screenHome() {
    UiScenery();
    drawTopBar(TextFormat("%s  #%d", P.nick.c_str(), P.id));
    const HeroDef& h = HEROES[P.selHero];
    if (!UiFighter(h.name)) drawHeroIcon({640, 270}, 80, P.selHero, {0, 1}, 1.0f, false);
    const char* nm = TextFormat("%s  (lvl %d)", h.name, P.level[P.selHero]);
    DrawText(nm, 640 - MeasureText(nm, 32) / 2, 380, 32, WHITE);
    DrawText(RARITY_NAME[h.rarity], 640 - MeasureText(RARITY_NAME[h.rarity], 20) / 2, 420, 20, RARITY_COL[h.rarity]);

    if (Btn({400, 460, 60, 54}, "<", 30, Color{90, 40, 50, 255})) selMode = (selMode + 2) % 3;
    if (Btn({820, 460, 60, 54}, ">", 30, Color{90, 40, 50, 255})) selMode = (selMode + 1) % 3;
    DrawText(MODE_NAMES[selMode], 640 - MeasureText(MODE_NAMES[selMode], 30) / 2, 470, 30, GOLD);
    DrawText(MODE_DESC[selMode], 640 - MeasureText(MODE_DESC[selMode], 16) / 2 + 0, 522, 16, LIGHTGRAY);

    if (Btn({490, 580, 300, 80}, "PLAY", 40, Color{200, 50, 50, 255})) startMatch(P.selHero, (Mode)selMode);

    if (Btn({40, 120, 230, 70}, "FIGHTERS", 26)) { state = ST_HEROES; viewHero = P.selHero; }
    if (Btn({40, 210, 230, 70}, "PATH OF GLORY", 24)) state = ST_ROAD;
    if (Btn({1010, 120, 230, 70}, "SHOP", 26)) state = ST_SHOP;
    if (Btn({1010, 210, 230, 70}, "HELL PASS", 26)) state = ST_PASS;
    if (Btn({1010, 300, 230, 70}, "FRIENDS", 26)) state = ST_FRIENDS;
    if (Btn({1010, 390, 230, 70}, "SETTINGS", 26)) state = ST_SETTINGS;
    int today = (int)(time(nullptr) / 86400);
    if (P.lastDaily != today) {
        if (Btn({40, 300, 230, 70}, "DAILY GIFT", 24, Color{40, 120, 60, 255})) {
            P.lastDaily = today;
            P.obols += 150;
            P.essence += 10;
            P.ichor += 5;
            saveProfile();
        }
    }
}

static const char* SETTING_TABS[7] = {"GENERAL", "CONTROLS", "GRAPHICS", "AUDIO", "INTERFACE", "PRIVACY", "EXTRA"};
static void settingRow(int y, const char* label, const char* value, bool changed) {
    DrawRectangleRounded({300, (float)y, 650, 48}, 0.18f, 8, Color{34, 18, 28, 255});
    DrawText(label, 320, y + 13, 18, RAYWHITE);
    DrawText(value, 720, y + 13, 18, changed ? GOLD : SKYBLUE);
}
static void screenSettings() {
    ClearBackground(Color{13, 6, 14, 255});
    drawTopBar("SETTINGS / НАСТРОЙКИ");
    for (int i=0;i<7;i++) {
        Rectangle r{18.0f, 100.0f + i*70.0f, 245, 54};
        if (Btn(r, SETTING_TABS[i], 18, settingsTab==i ? Color{145,75,30,255} : Color{65,35,48,255})) settingsTab=i;
    }
    DrawRectangleRounded({285, 90, 970, 555}, 0.025f, 8, Color{22, 12, 22, 255});
    int y=115;
    auto toggle=[&](const char* label, bool& v) { settingRow(y,label,"",false); if (Btn({930,(float)y,280,42},v?"ON / ВКЛ":"OFF / ВЫКЛ",18,v?Color{35,115,70,255}:Color{100,45,50,255})) {v=!v; saveProfile();} y+=57; };
    auto cycle=[&](const char* label, const char* value, auto fn) { settingRow(y,label,"",false); if (Btn({930,(float)y,280,42},value,18,Color{85,55,85,255})) {fn(); saveProfile();} y+=57; };
    if (settingsTab==0) {
        const char* langs[4]={"ENGLISH","РУССКИЙ","POLSKI","TÜRKÇE"};
        cycle("Language / Язык",langs[GS.language],[&](){GS.language=(GS.language+1)%4;});
        cycle("UI scale / Масштаб интерфейса",TextFormat("%d%%",GS.uiScale),[&](){GS.uiScale=GS.uiScale>=120?80:GS.uiScale+10;});
        toggle("Notifications / Уведомления",GS.notifications);
        toggle("Streamer mode / Режим стримера",GS.streamerMode);
        toggle("Subtitles / Субтитры",GS.subtitles);
        DrawText("Account, support, privacy policy and version info are planned for connected services.",320,y+8,15,GRAY);
    } else if (settingsTab==1) {
        cycle("Movement sensitivity / Чувствительность движения",TextFormat("%d%%",GS.joystickSensitivity),[&](){GS.joystickSensitivity=GS.joystickSensitivity>=150?50:GS.joystickSensitivity+10;});
        cycle("Aim sensitivity / Чувствительность прицела",TextFormat("%d%%",GS.aimSensitivity),[&](){GS.aimSensitivity=GS.aimSensitivity>=150?50:GS.aimSensitivity+10;});
        toggle("Vibration / Вибрация",GS.vibration);
        DrawText("Touch HUD editor, button placement and multi-layout profiles: planned for Android match HUD.",320,y+8,15,GRAY);
    } else if (settingsTab==2) {
        const char* q[4]={"LOW","MEDIUM","HIGH","ULTRA"};
        cycle("Graphics quality / Качество графики",q[GS.graphics],[&](){GS.graphics=(GS.graphics+1)%4;});
        cycle("Frame rate / Частота кадров",TextFormat("%d FPS",GS.targetFps),[&](){GS.targetFps=GS.targetFps==30?60:GS.targetFps==60?90:GS.targetFps==90?120:30; SetTargetFPS(GS.targetFps);});
        toggle("Auto graphics / Автографика",GS.autoGraphics);
        toggle("Energy saving / Энергосбережение",GS.energySaving);
        toggle("Reduced effects / Меньше эффектов",GS.reducedEffects);
    } else if (settingsTab==3) {
        cycle("Music volume / Музыка",TextFormat("%d%%",GS.musicVolume),[&](){GS.musicVolume=(GS.musicVolume+10)%110;});
        cycle("Sound effects / Эффекты",TextFormat("%d%%",GS.sfxVolume),[&](){GS.sfxVolume=(GS.sfxVolume+10)%110;});
        cycle("Character voices / Голоса",TextFormat("%d%%",GS.voiceVolume),[&](){GS.voiceVolume=(GS.voiceVolume+10)%110;});
        cycle("Interface sounds / Интерфейс",TextFormat("%d%%",GS.uiVolume),[&](){GS.uiVolume=(GS.uiVolume+10)%110;});
        DrawText("Volume preferences are saved; audio playback mixer is not yet integrated.",320,y+8,15,ORANGE);
    } else if (settingsTab==4) {
        toggle("Damage numbers / Цифры урона",GS.damageNumbers);
        toggle("Health bars / Полоски здоровья",GS.showHealthBars);
        toggle("Hints / Подсказки",GS.showHints);
        toggle("Color assist / Помощь с цветами",GS.colorAssist);
    } else if (settingsTab==5) {
        toggle("Friend invitations / Приглашения",GS.inviteFriends);
        toggle("Friend requests / Заявки в друзья",GS.friendRequests);
        toggle("Show online status / Статус онлайн",GS.showOnline);
        toggle("Private messages / Личные сообщения",GS.privateMessages);
        toggle("Chat filter / Фильтр чата",GS.chatFilter);
        DrawText("Report, block and moderation tools require the production account server.",320,y+8,15,ORANGE);
    } else {
        DrawText("Clear cache",320,y,20,LIGHTGRAY); y+=45;
        DrawText("Verify game files",320,y,20,LIGHTGRAY); y+=45;
        DrawText("Repeat tutorial",320,y,20,LIGHTGRAY); y+=45;
        DrawText("Performance diagnostics",320,y,20,LIGHTGRAY); y+=45;
        DrawText("These actions will be connected to Android packaging and services.",320,y+8,15,GRAY);
    }
    if (Btn({1040,655,200,48},"RESET TAB",18,Color{110,45,45,255})) {
        if(settingsTab==0) GS=GameSettings();
        else if(settingsTab==2) {GS.graphics=2;GS.targetFps=60;GS.autoGraphics=false;GS.energySaving=false;GS.reducedEffects=false;}
        saveProfile();
    }
    if (BackBtn()) { saveProfile(); state=ST_HOME; }
}

static void screenHeroes() {
    ClearBackground(Color{20, 8, 14, 255});
    drawTopBar("FIGHTERS");
    const float cw = 225, ch = 96, gap = 12;
    Rectangle area = {20, 80, 960, 570};
    float rows = (float)((NUM_HEROES + 3) / 4);
    float maxScroll = fmaxf(0.0f, rows * (ch + gap) - area.height);
    heroScroll = Clamp(heroScroll - ScrollDelta() * 60.0f, 0.0f, maxScroll);
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    for (int i = 0; i < NUM_HEROES; i++) {
        int col = i % 4, row = i / 4;
        Rectangle c = {area.x + (float)col * (cw + gap), area.y + (float)row * (ch + gap) - heroScroll, cw, ch};
        if (c.y + ch < area.y || c.y > area.y + area.height) continue;
        const HeroDef& h = HEROES[i];
        bool un = P.unlocked[i];
        DrawRectangleRec(c, Color{38, 18, 28, 255});
        DrawRectangleLinesEx(c, i == viewHero ? 4 : 2, i == viewHero ? RARITY_COL[h.rarity] : Color{90, 50, 60, 255});
        drawHeroIcon({c.x + 40, c.y + 55}, 22, i, {0, 1}, un ? 1.0f : 0.35f, false);
        DrawText(h.name, (int)c.x + 80, (int)c.y + 10, 16, un ? WHITE : GRAY);
        DrawText(RARITY_NAME[h.rarity], (int)c.x + 80, (int)c.y + 34, 14, RARITY_COL[h.rarity]);
        if (un) DrawText(TextFormat("Level %d", P.level[i]), (int)c.x + 80, (int)c.y + 56, 16, LIGHTGRAY);
        else if (h.unlock > 0) DrawText(TextFormat("Road: %d souls", h.unlock), (int)c.x + 80, (int)c.y + 56, 14, GRAY);
        else DrawText("Cases only", (int)c.x + 80, (int)c.y + 56, 14, GRAY);
        if (CheckCollisionPointRec(GetMousePosition(), c) && CheckCollisionPointRec(GetMousePosition(), area) &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            viewHero = i;
    }
    EndScissorMode();

    // detail panel
    const HeroDef& h = HEROES[viewHero];
    Rectangle pn = {990, 80, 270, 570};
    DrawRectangleRec(pn, Color{30, 14, 22, 255});
    DrawRectangleLinesEx(pn, 3, RARITY_COL[h.rarity]);
    drawHeroIcon({pn.x + 135, pn.y + 70}, 40, viewHero, {0, 1}, 1.0f, false);
    DrawText(h.name, (int)pn.x + 12, (int)pn.y + 130, 22, WHITE);
    DrawText(h.title, (int)pn.x + 12, (int)pn.y + 158, 15, LIGHTGRAY);
    DrawText(TextFormat("%s  -  %s", RARITY_NAME[h.rarity], h.side == ANGEL ? "HEAVEN" : "HELL"),
             (int)pn.x + 12, (int)pn.y + 180, 15, RARITY_COL[h.rarity]);
    int lv = P.level[viewHero];
    DrawText(TextFormat("Level %d", lv), (int)pn.x + 12, (int)pn.y + 204, 18, WHITE);
    DrawText(TextFormat("HP    %d", (int)(h.hp * lvlMult(lv))), (int)pn.x + 12, (int)pn.y + 232, 16, LIGHTGRAY);
    DrawText(TextFormat("DMG   %d x%d", (int)(h.dmg * lvlMult(lv)), h.pellets), (int)pn.x + 12, (int)pn.y + 254, 16, LIGHTGRAY);
    DrawText(TextFormat("SPEED %d   RANGE %d", (int)h.speed, (int)h.range), (int)pn.x + 12, (int)pn.y + 276, 16, LIGHTGRAY);
    DrawText(TextFormat("SUPER: %s", h.supName), (int)pn.x + 12, (int)pn.y + 306, 16, Color{255, 220, 100, 255});
    DrawText(h.desc, (int)pn.x + 12, (int)pn.y + 330, 14, Color{190, 170, 180, 255});

    if (P.unlocked[viewHero]) {
        if (lv < 11) {
            static const int COST_ESS[10] = {20, 30, 50, 80, 130, 210, 340, 550, 890, 1440};
            static const int COST_OBO[10] = {20, 35, 75, 140, 290, 480, 800, 1250, 1900, 3000};
            int ce = COST_ESS[lv - 1];
            int co = COST_OBO[lv - 1];
            DrawText(TextFormat("Upgrade: %d essence + %d obols", ce, co), (int)pn.x + 12, (int)pn.y + 400, 14, GRAY);
            if (Btn({pn.x + 12, pn.y + 424, 246, 50}, "UPGRADE", 24, Color{60, 110, 170, 255}, P.essence >= ce && P.obols >= co)) {
                P.essence -= ce;
                P.obols -= co;
                P.level[viewHero]++;
                saveProfile();
            }
        } else {
            DrawText("MAX LEVEL", (int)pn.x + 12, (int)pn.y + 430, 20, GOLD);
        }
        if (Btn({pn.x + 12, pn.y + 490, 246, 56}, P.selHero == viewHero ? "SELECTED" : "SELECT", 26,
                Color{40, 130, 60, 255}, P.selHero != viewHero)) {
            P.selHero = viewHero;
            saveProfile();
        }
    } else {
        const char* t = h.unlock > 0 ? TextFormat("Unlock on Path of Glory at %d souls, or find in cases.", h.unlock)
                                     : "Found only in cases.";
        DrawText(t, (int)pn.x + 12, (int)pn.y + 420, 14, Color{255, 150, 120, 255});
    }
    if (BackBtn()) state = ST_HOME;
}

static void screenRoad() {
    ClearBackground(Color{20, 8, 14, 255});
    drawTopBar("PATH OF GLORY");
    DrawText(TextFormat("Your souls: %d / 40000", P.souls), 20, 76, 22, Color{200, 160, 255, 255});
    if (Btn({1000, 72, 260, 40}, "CLAIM ALL", 22, Color{40, 130, 60, 255})) {
        for (size_t i = 0; i < road.size(); i++)
            if (P.souls >= road[i].souls && P.roadClaimed[i] == '0') { applyReward(road[i].r); P.roadClaimed[i] = '1'; }
        saveProfile();
    }
    Rectangle area = {20, 120, 1240, 530};
    const float rh = 56;
    float maxScroll = fmaxf(0.0f, (float)road.size() * rh - area.height);
    roadScroll = Clamp(roadScroll - ScrollDelta() * 60.0f, 0.0f, maxScroll);
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    for (size_t i = 0; i < road.size(); i++) {
        Rectangle r = {area.x, area.y + (float)i * rh - roadScroll, area.width, rh - 6};
        if (r.y + rh < area.y || r.y > area.y + area.height) continue;
        bool reached = P.souls >= road[i].souls;
        bool claimed = P.roadClaimed[i] == '1';
        DrawRectangleRec(r, reached ? Color{44, 24, 34, 255} : Color{28, 14, 20, 255});
        DrawRectangleLinesEx(r, 2, road[i].r.type == RW_HERO ? GOLD : Color{80, 45, 55, 255});
        DrawText(TextFormat("%d SOULS", road[i].souls), (int)r.x + 14, (int)r.y + 14, 24, reached ? WHITE : GRAY);
        DrawText(rewardText(road[i].r), (int)r.x + 260, (int)r.y + 14, 24,
                 road[i].r.type == RW_HERO ? GOLD : (reached ? LIGHTGRAY : GRAY));
        if (claimed) DrawText("CLAIMED", (int)r.x + 1080, (int)r.y + 14, 22, GRAY);
        else if (reached && CheckCollisionPointRec(GetMousePosition(), area)) {
            if (Btn({r.x + 1040, r.y + 6, 180, 38}, "CLAIM", 22, Color{40, 130, 60, 255})) {
                applyReward(road[i].r);
                P.roadClaimed[i] = '1';
                saveProfile();
            }
        } else if (!reached) DrawText("LOCKED", (int)r.x + 1080, (int)r.y + 14, 22, Color{120, 80, 90, 255});
    }
    EndScissorMode();
    if (BackBtn()) state = ST_HOME;
}

static void screenPass() {
    ClearBackground(Color{20, 8, 14, 255});
    drawTopBar("HELL PASS");
    int tiers = std::min(30, P.passXp / 100);
    DrawText(TextFormat("Pass XP: %d   Tier %d / 30   (100 XP per tier, earn XP in matches)", P.passXp, tiers),
             20, 76, 20, LIGHTGRAY);
    if (!P.passPremium) {
        if (Btn({980, 72, 280, 40}, "UNLOCK PREMIUM  150 ICHOR", 18, Color{170, 90, 30, 255}, P.ichor >= 150)) {
            P.ichor -= 150;
            P.passPremium = true;
            saveProfile();
        }
    } else DrawText("PREMIUM ACTIVE", 1060, 80, 22, GOLD);
    DrawText("FREE", 330, 122, 20, LIGHTGRAY);
    DrawText("PREMIUM", 850, 122, 20, GOLD);
    Rectangle area = {20, 150, 1240, 500};
    const float rh = 60;
    float maxScroll = fmaxf(0.0f, 30.0f * rh - area.height);
    passScroll = Clamp(passScroll - ScrollDelta() * 60.0f, 0.0f, maxScroll);
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    for (int t = 1; t <= 30; t++) {
        Rectangle r = {area.x, area.y + (float)(t - 1) * rh - passScroll, area.width, rh - 6};
        if (r.y + rh < area.y || r.y > area.y + area.height) continue;
        bool reached = tiers >= t;
        DrawRectangleRec(r, reached ? Color{44, 24, 34, 255} : Color{28, 14, 20, 255});
        DrawRectangleLinesEx(r, 2, Color{80, 45, 55, 255});
        DrawText(TextFormat("TIER %d", t), (int)r.x + 14, (int)r.y + 16, 22, reached ? WHITE : GRAY);
        for (int side = 0; side < 2; side++) {
            bool prem = (side == 1);
            Reward rw = passReward(t, prem);
            float bx = r.x + (prem ? 640.0f : 130.0f);
            DrawText(rewardText(rw), (int)bx, (int)r.y + 16, 20, prem ? GOLD : LIGHTGRAY);
            std::string& cl = prem ? P.passPrem : P.passFree;
            bool can = reached && (!prem || P.passPremium);
            if (cl[(size_t)t - 1] == '1') DrawText("CLAIMED", (int)bx + 250, (int)r.y + 16, 18, GRAY);
            else if (can && CheckCollisionPointRec(GetMousePosition(), area)) {
                if (Btn({bx + 240, r.y + 8, 130, 36}, "CLAIM", 20, Color{40, 130, 60, 255})) {
                    applyReward(rw);
                    cl[(size_t)t - 1] = '1';
                    saveProfile();
                }
            } else DrawText(can ? "" : "LOCKED", (int)bx + 250, (int)r.y + 16, 18, Color{120, 80, 90, 255});
        }
    }
    EndScissorMode();
    if (BackBtn()) state = ST_HOME;
}

static void screenShop() {
    ClearBackground(Color{20, 8, 14, 255});
    drawTopBar("SHOP");
    DrawText("Everything is bought with in-game currency only. No real money.", 20, 76, 20, LIGHTGRAY);
    DrawText("Standard case odds: Common 60%  Rare 30%  Epic 8.47%  Mythic 1.5%  Legendary 0.03%", 20, 104, 18, GRAY);
    DrawText("Abyssal case odds: Rare 55%  Epic 34%  Mythic 10.97%  Legendary 0.03%", 20, 128, 18, GRAY);
    DrawText("Duplicates turn into essence and obols.", 20, 152, 18, GRAY);

    float y = 200;
    if (Btn({60, y, 560, 70}, "STANDARD CASE  -  200 OBOLS", 26, Color{150, 90, 40, 255}, P.obols >= 200)) {
        P.obols -= 200;
        startCase(false);
    }
    if (Btn({660, y, 560, 70}, "ABYSSAL CASE  -  60 ICHOR", 26, Color{110, 40, 160, 255}, P.ichor >= 60)) {
        P.ichor -= 60;
        startCase(true);
    }
    y += 100;
    if (Btn({60, y, 560, 70}, TextFormat("OPEN FREE CASE  (%d)", P.freeCases), 26, Color{40, 130, 60, 255}, P.freeCases > 0)) {
        P.freeCases--;
        startCase(false);
    }
    y += 100;
    if (Btn({60, y, 560, 70}, "50 ESSENCE  -  100 OBOLS", 26, Color{60, 110, 170, 255}, P.obols >= 100)) {
        P.obols -= 100;
        P.essence += 50;
        saveProfile();
    }
    if (Btn({660, y, 560, 70}, "500 OBOLS  -  10 ICHOR", 26, Color{170, 140, 40, 255}, P.ichor >= 10)) {
        P.ichor -= 10;
        P.obols += 500;
        saveProfile();
    }
    if (BackBtn()) state = ST_HOME;
}

static void screenCase() {
    ClearBackground(Color{20, 8, 14, 255});
    drawTopBar("OPENING CASE");
    const float spinDur = 3.0f;
    spinT += GetFrameTime();
    DrawRectangle(340, 190, 600, 280, Color{30, 14, 22, 255});
    DrawRectangleLinesEx({340, 190, 600, 280}, 4, GOLD);
    if (spinT < spinDur) {
        int idx = ((int)(spinT * 12.0f) * 7 + 3) % NUM_HEROES;
        drawHeroIcon({640, 300}, 50, idx, {0, 1}, 1.0f, false);
        const char* n = HEROES[idx].name;
        DrawText(n, 640 - MeasureText(n, 32) / 2, 390, 32, WHITE);
        DrawText(RARITY_NAME[HEROES[idx].rarity], 640 - MeasureText(RARITY_NAME[HEROES[idx].rarity], 20) / 2, 430, 20,
                 RARITY_COL[HEROES[idx].rarity]);
    } else {
        const HeroDef& h = HEROES[caseHero];
        DrawCircle(640, 300, 90, Fade(RARITY_COL[h.rarity], 0.35f));
        drawHeroIcon({640, 300}, 55, caseHero, {0, 1}, 1.0f, false);
        DrawText(h.name, 640 - MeasureText(h.name, 34) / 2, 385, 34, WHITE);
        DrawText(RARITY_NAME[h.rarity], 640 - MeasureText(RARITY_NAME[h.rarity], 22) / 2, 425, 22, RARITY_COL[h.rarity]);
        DrawText(caseMsg.c_str(), 640 - MeasureText(caseMsg.c_str(), 22) / 2, 520, 22, GOLD);
        if (Btn({490, 580, 300, 64}, "AWESOME", 28)) state = ST_SHOP;
    }
}

static void screenFriends() {
    ClearBackground(Color{20, 8, 14, 255});
    drawTopBar("FRIENDS");
    if (kidMode()) {
        DrawText("Friends and chat are turned off for players under 13.", 260, 300, 28, LIGHTGRAY);
        if (BackBtn()) state = ST_HOME;
        return;
    }
    DrawText(TextFormat("YOUR ID: %d", P.id), 20, 76, 26, GOLD);
    if (TextField({20, 118, 250, 40}, P.server, 40, 3, 10, "server host:port")) { /* enter does nothing */ }
    if (Btn({280, 118, 120, 40}, "CONNECT", 18)) connectServer();
    DrawText(netStatus.c_str(), 20, 164, 18, NetIsConnected() ? GREEN : Color{255, 140, 100, 255});

    bool onlineOk = NetIsConnected();
    if (TextField({20, 196, 250, 40}, fAdd, 6, 1, 11, "friend ID")) { /* enter */ }
    if (Btn({280, 196, 120, 40}, "ADD", 20, Color{40, 130, 60, 255}, onlineOk && fAdd.size() == 6)) {
        NetSend(TextFormat("ADD %s", fAdd.c_str()));
        fAdd.clear();
    }
    float y = 250;
    for (size_t i = 0; i < reqs.size() && i < 3; i++) {
        DrawText(TextFormat("%s #%d wants to be friends", reqs[i].second.c_str(), reqs[i].first), 20, (int)y + 8, 14, LIGHTGRAY);
        if (Btn({320, y, 80, 30}, "OK", 18, Color{40, 130, 60, 255})) {
            NetSend(TextFormat("ACCEPT %d", reqs[i].first));
            reqs.erase(reqs.begin() + (long)i);
            break;
        }
        y += 36;
    }
    y = std::max(y, 300.0f) + 10;
    DrawText("Friends", 20, (int)y, 20, WHITE);
    y += 28;
    for (const Friend& f : friendsList) {
        if (y > 640) break;
        Rectangle r = {20, y, 380, 40};
        DrawRectangleRec(r, chatWith == f.id ? Color{60, 30, 44, 255} : Color{36, 18, 26, 255});
        DrawCircle((int)r.x + 20, (int)r.y + 20, 7, f.online ? GREEN : GRAY);
        DrawText(TextFormat("%s  #%d", f.nick.c_str(), f.id), (int)r.x + 40, (int)r.y + 10, 20, WHITE);
        if (CheckCollisionPointRec(GetMousePosition(), r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) chatWith = f.id;
        y += 46;
    }

    // chat panel
    Rectangle cp = {420, 76, 840, 490};
    DrawRectangleRec(cp, Color{26, 12, 18, 255});
    DrawRectangleLinesEx(cp, 2, Color{90, 50, 60, 255});
    if (chatWith == 0) {
        DrawText("Select a friend to chat", (int)cp.x + 250, (int)cp.y + 220, 24, GRAY);
    } else {
        std::vector<ChatMsg>& log = chats[chatWith];
        int maxLines = 14;
        int start = std::max(0, (int)log.size() - maxLines);
        float ly = cp.y + 10;
        for (int k = start; k < (int)log.size(); k++) {
            const ChatMsg& m = log[(size_t)k];
            float lx = m.mine ? cp.x + cp.width - 20 : cp.x + 20;
            if (m.emote >= 0) {
                float ex = m.mine ? lx - 22 : lx + 22;
                drawEmote(m.emote, {ex, ly + 16}, 18);
            } else {
                int tw = MeasureText(m.text.c_str(), 20);
                float tx = m.mine ? lx - (float)tw : lx;
                DrawText(m.text.c_str(), (int)tx, (int)ly + 6, 20, m.mine ? Color{150, 220, 255, 255} : WHITE);
            }
            ly += 34;
        }
    }
    bool send = TextField({420, 580, 650, 44}, fChat, 120, 0, 12, "message");
    bool canChat = onlineOk && chatWith != 0;
    if ((Btn({1080, 580, 180, 44}, "SEND", 22, Color{40, 130, 60, 255}, canChat) || send) && canChat && !fChat.empty()) {
        NetSend(TextFormat("MSG %d %s", chatWith, fChat.c_str()));
        chats[chatWith].push_back({true, fChat, -1});
        fChat.clear();
    }
    for (int e = 0; e < 8; e++) {
        Rectangle er = {420.0f + (float)e * 52.0f, 634, 46, 46};
        DrawRectangleRec(er, Color{36, 18, 26, 255});
        drawEmote(e, {er.x + 23, er.y + 23}, 19);
        if (canChat && CheckCollisionPointRec(GetMousePosition(), er) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            NetSend(TextFormat("EMO %d %d", chatWith, e));
            chats[chatWith].push_back({true, "", e});
        }
    }
    DrawText("Match invites over the network are not included yet.", 850, 650, 14, GRAY);
    if (BackBtn()) state = ST_HOME;
}

static void screenOver() {
    if (!matchRewarded) finishMatch();
    DrawRectangle(0, 0, SW, SH, Fade(BLACK, 0.8f));
    const char* t1 = playerWon ? "VICTORY!" : "DEFEATED";
    DrawText(t1, SW / 2 - MeasureText(t1, 90) / 2, 150, 90, playerWon ? GOLD : Color{230, 70, 60, 255});
    if (mode == M_SHOWDOWN)
        DrawText(TextFormat("Rank #%d   Kills: %d", playerRank, bs[0].kills), 500, 270, 30, WHITE);
    else
        DrawText(TextFormat("Kills: %d", bs[0].kills), 560, 270, 30, WHITE);
    DrawText(TextFormat("Souls   %+d", rewSouls), 520, 330, 28, Color{200, 160, 255, 255});
    DrawText(TextFormat("Obols   +%d", rewObols), 520, 370, 28, GOLD);
    DrawText(TextFormat("Essence +%d", rewEss), 520, 410, 28, SKYBLUE);
    DrawText(TextFormat("Pass XP +%d", rewXp), 520, 450, 28, Color{255, 140, 100, 255});
    if (Btn({490, 540, 300, 70}, "CONTINUE", 30)) state = ST_HOME;
}

// ---------------------------------------------------------------- main
int main() {
    SetRandomSeed((unsigned int)time(nullptr));
    InitWindow(SW, SH, "ABYSS ARENA");
    SetExitKey(KEY_NULL);
    SetTargetFPS(GS.targetFps);
    PlatformInit();

    UiLoad();
    buildRoad();
    initProfile();
    state = loadProfile() ? ST_HOME : ST_REG;

    bool quit = false;
    while (!quit && !WindowShouldClose()) {
        float dt = fminf(GetFrameTime(), 0.05f);
        pollNet();

        static bool wasFocused = true;
        if (wasFocused && !IsWindowFocused()) saveProfile();
        wasFocused = IsWindowFocused();

        bool back = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK);
#ifdef PLATFORM_ANDROID
        if (kbTarget) back = false;
#endif
        if (back) {
            if (state == ST_HOME) quit = true;
            else if (state == ST_REG) {}
            else if (state == ST_CASE && spinT < 3.0f) {}
            else if (state == ST_OVER) state = ST_HOME;
            else state = ST_HOME;
        }

        Camera2D cam = {};
        cam.offset = {SW / 2.0f, SH / 2.0f};
        cam.zoom = 1.0f;
        cam.rotation = 0.0f;
        if (state == ST_PLAY || state == ST_OVER) {
            if (bs[0].alive) camTarget = Vector2Lerp(camTarget, bs[0].pos, 0.15f);
            cam.target = camTarget;
        }
        if (state == ST_PLAY) { updateTouchControls(); updateGame(dt, cam); }

        BeginDrawing();
        ClearBackground(Color{12, 4, 8, 255});
#ifdef PLATFORM_ANDROID
        if (kbTarget) DrawKeyboard(); else
#endif
        switch (state) {
            case ST_REG: screenReg(); break;
            case ST_HOME: screenHome(); break;
            case ST_HEROES: screenHeroes(); break;
            case ST_ROAD: screenRoad(); break;
            case ST_SHOP: screenShop(); break;
            case ST_PASS: screenPass(); break;
            case ST_CASE: screenCase(); break;
            case ST_FRIENDS: screenFriends(); break;
            case ST_SETTINGS: screenSettings(); break;
            case ST_PLAY:
            case ST_OVER: {
                BeginMode2D(cam);
                drawWorld();
                if (state == ST_PLAY && bs[0].alive) {
                    const Brawler& p = bs[0];
                    const HeroDef& h = HEROES[p.hero];
                    Vector2 e = Vector2Add(p.pos, Vector2Scale(p.aim, h.range));
                    DrawLineEx(p.pos, e, 3.0f, Fade(h.color, 0.35f));
                    DrawCircleV(e, 6, Fade(h.color, 0.5f));
                }
                EndMode2D();
                drawHUD();
                if (state == ST_PLAY) drawTouchControls();
                if (state == ST_OVER) screenOver();
            } break;
        }
        static GameState shown = ST_REG;
        static float fade = 0;
        if (state != shown) { shown = state; fade = 1.0f; }
        if (fade > 0) { DrawRectangle(0, 0, SW, SH, Fade(BLACK, fade)); fade -= dt * 4; }
        EndDrawing();
        while (GetCharPressed() > 0) {}
    }
    saveProfile();
    NetClose();
    CloseWindow();
    return 0;
}
