#pragma once
// Look of the interface: assets, font, buttons, main menu scenery.
#include <cmath>
#include <map>
#include <string>
#ifdef PLATFORM_ANDROID
#define ASSET_DIR ""
#else
#define ASSET_DIR "assets/game/"
#endif
static Font uiFont;
static Texture2D uiBg;
static std::map<std::string, Texture2D> uiArt;
static void UiLoad() {
    int cp[95 + 96], n = 0;
    for (int c = 32; c < 127; ++c) cp[n++] = c;
    for (int c = 0x400; c < 0x460; ++c) cp[n++] = c;  // Cyrillic
    uiFont = LoadFontEx(ASSET_DIR "font.ttf", 64, cp, n);
    SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR);
    uiBg = LoadTexture(ASSET_DIR "menu_bg.png");
}
static int UiMeasure(const char* t, int fs) { return (int)MeasureTextEx(uiFont, t, (float)fs, 1).x; }
static void UiText(const char* t, int x, int y, int fs, Color c) {
    DrawTextEx(uiFont, t, {(float)x + 2, (float)y + 2}, (float)fs, 1, Fade(BLACK, 0.7f * c.a / 255.0f));
    DrawTextEx(uiFont, t, {(float)x, (float)y}, (float)fs, 1, c);
}
static void UiButton(Rectangle r, const char* t, int fs, Color base, bool enabled, bool down) {
    if (!enabled) base = Color{60, 50, 55, 255};
    if (down) r = {r.x + 3, r.y + 3, r.width - 6, r.height - 6};
    Color dark = {(unsigned char)(base.r / 3), (unsigned char)(base.g / 3), (unsigned char)(base.b / 3), 240};
    DrawRectangleRounded({r.x, r.y + 5, r.width, r.height}, 0.28f, 8, Fade(BLACK, 0.45f));
    DrawRectangleRounded(r, 0.28f, 8, dark);
    DrawRectangleGradientV((int)r.x + 8, (int)r.y + 4, (int)r.width - 16, (int)r.height - 8, base, dark);
    DrawRectangleRoundedLinesEx(r, 0.28f, 8, 3, Color{232, 188, 92, 255});
    while (fs > 12 && UiMeasure(t, fs) > r.width - 16) fs--;
    UiText(t, (int)(r.x + (r.width - UiMeasure(t, fs)) / 2), (int)(r.y + (r.height - fs) / 2), fs, enabled ? WHITE : GRAY);
}
static void UiScenery() {
    DrawTexture(uiBg, 0, 0, WHITE);
    float t = (float)GetTime();
    for (int i = 0; i < 50; ++i) {  // golden motes on the left, embers on the right
        float x = fmodf(i * 137.0f, 1280.0f) + sinf(t + i) * 14;
        float y = 720 - fmodf(t * (18 + i % 7 * 6) + i * 91.0f, 740.0f);
        DrawCircleV({x, y}, 1.5f + i % 3, Fade(x < 640 ? GOLD : ORANGE, 0.55f));
    }
}
// Platform under the fighter. Returns false while there is no artwork file.
static bool UiFighter(const char* name) {
    float t = (float)GetTime();
    DrawCircleGradient(640, 260, 190 + sinf(t * 2) * 8, Fade(GOLD, 0.35f), Fade(GOLD, 0.0f));
    DrawEllipse(640, 368, 150, 18, Fade(BLACK, 0.55f));
    DrawEllipseLines(640, 368, 150, 18, GOLD);
    std::string key = name;
    for (char& c : key) c = (c >= 'A' && c <= 'Z') ? c + 32 : c;
    if (!uiArt.count(key)) uiArt[key] = LoadTexture((std::string(ASSET_DIR) + key + ".png").c_str());
    Texture2D a = uiArt[key];
    if (a.id != 0) SetTextureFilter(a, TEXTURE_FILTER_BILINEAR);
    if (a.id == 0) return false;
    float h = 300, w = h * a.width / a.height, bob = sinf(t * 2) * 5;
    DrawTexturePro(a, {0, 0, (float)a.width, (float)a.height}, {640 - w / 2, 72 + bob, w, h}, {0, 0}, 0, WHITE);
    return true;
}
#define DrawText UiText
#define MeasureText UiMeasure
