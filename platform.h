#pragma once
// Android-specific glue. On desktop every helper behaves as before.
#include <string>
#ifdef PLATFORM_ANDROID
#include <android_native_app_glue.h>
#include <unistd.h>
extern "C" struct android_app* GetAndroidApp(void);
static std::string* kbTarget = nullptr;
static int kbMax = 0, kbKind = 0, kbId = 0, kbDone = 0;
// Saves go to the app's private folder.
static void PlatformInit() { chdir(GetAndroidApp()->activity->internalDataPath); }
static float ScrollDelta() {
    static float last = 0; static bool held = false;
    float d = 0;
    if (GetTouchPointCount() > 0) { float y = GetMousePosition().y; if (held) d = (y - last) / 60.0f; last = y; held = true; }
    else held = false;
    return d;
}
// Full-screen keyboard (NativeActivity has no convenient text input).
static void DrawKeyboard() {
    static const char* rows[4] = {"1234567890", "qwertyuiop", "asdfghjkl_", "zxcvbnm.-:"};
    static bool shift = false;
    Vector2 m = GetMousePosition();
    bool tap = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    auto key = [&](Rectangle r, const char* t) {
        DrawRectangleRounded(r, 0.2f, 6, Color{90, 40, 50, 255});
        DrawText(t, (int)(r.x + (r.width - MeasureText(t, 30)) / 2), (int)r.y + 25, 30, WHITE);
        return tap && CheckCollisionPointRec(m, r);
    };
    DrawText(kbTarget->c_str(), 100, 90, 48, WHITE);
    for (int y = 0; y < 4; ++y) for (int x = 0; x < 10; ++x) {
        char c = rows[y][x];
        if (shift && c >= 'a' && c <= 'z') c -= 32;
        char t[2] = {c, 0};
        bool ok = kbKind == 1 ? (c >= '0' && c <= '9')
                : kbKind == 2 ? (c != '.' && c != '-' && c != ':')
                : kbKind == 3 ? c != '_' : true;
        if (key({100.0f + x * 108, 180.0f + y * 90, 100, 80}, t) && ok && (int)kbTarget->size() < kbMax) kbTarget->push_back(c);
    }
    if (key({100, 560, 200, 80}, "ABC")) shift = !shift;
    if (key({320, 560, 320, 80}, "SPACE") && kbKind == 0 && (int)kbTarget->size() < kbMax) kbTarget->push_back(' ');
    if (key({660, 560, 220, 80}, "DELETE") && !kbTarget->empty()) kbTarget->pop_back();
    if (key({900, 560, 272, 80}, "DONE") || IsKeyPressed(KEY_BACK)) { kbDone = kbId; kbTarget = nullptr; }
}
#else
static void PlatformInit() {}
static float ScrollDelta() { return GetMouseWheelMove(); }
#endif
