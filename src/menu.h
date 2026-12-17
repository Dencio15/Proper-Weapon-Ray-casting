#pragma once
#include "menu_state.h"

enum class MenuKind { Toggle, Origin, Float, Milliseconds, Int, Byte, Colour, Key };
struct MenuItem {
    const char* label;
    const char* section;
    const char* key;
    MenuKind kind;
    void* value;
    float step = 1.0f, min = 0.0f, max = 1.0f;
    bool dirty = false;
};
MenuItem g_menuItems[] = {
    {"Leaning", "Lean", "Enabled", MenuKind::Toggle, &g_cfg.lean},
    {"Lean left key", "Lean", "LeftKey", MenuKind::Key, &g_cfg.leanLeft},
    {"Lean right key", "Lean", "RightKey", MenuKind::Key, &g_cfg.leanRight},
    {"Body angle", "Lean", "BodyDegrees", MenuKind::Float, &g_cfg.leanBody, 1, 0, 30},
    {"Camera offset (m)", "Lean", "CameraOffset", MenuKind::Float, &g_cfg.leanCamera, 0.025f, 0, 0.6f},
    {"Camera roll", "Lean", "CameraRollDegrees", MenuKind::Float, &g_cfg.leanRoll, 1, 0, 15},
    {"Lean easing (ms)", "Lean", "TransitionMs", MenuKind::Milliseconds, &g_cfg.leanTime, 0.025f, 0.03f, 1},
    {"Align shots", "Aim", "AlignShots", MenuKind::Toggle, &g_cfg.alignShots},
    {"Shot starts at", "Aim", "ShotFrom", MenuKind::Origin, &g_cfg.fromMuzzle},
    {"Obstruction marker", "Marker", "Enabled", MenuKind::Toggle, &g_cfg.marker},
    {"Hide blocked crosshair", "Marker", "HideCrosshair", MenuKind::Toggle, &g_cfg.hideCrosshair},
    {"Marker size (m)", "Marker", "Size", MenuKind::Float, &g_cfg.size, 0.01f, 0.01f, 1},
    {"Marker minimum (px)", "Marker", "MinPx", MenuKind::Float, &g_cfg.minPx, 1, 1, 100},
    {"Marker maximum (px)", "Marker", "MaxPx", MenuKind::Float, &g_cfg.maxPx, 1, 1, 200},
    {"Marker distance (m)", "Marker", "MaxDistance", MenuKind::Float, &g_cfg.maxDistance, 5, 5, 500},
    {"Obstruction tolerance (m)", "Marker", "Tolerance", MenuKind::Float, &g_cfg.tolerance, 0.05f, 0, 2},
    {"Marker smoothing", "Marker", "Smoothing", MenuKind::Float, &g_cfg.smoothing, 1, 1, 60},
    {"Marker fade speed", "Marker", "Fade", MenuKind::Float, &g_cfg.fade, 1, 1, 60},
    {"Marker red", "Marker", "Colour", MenuKind::Colour, &g_cfg.colour.r, 5, 0, 255},
    {"Marker green", "Marker", "Colour", MenuKind::Colour, &g_cfg.colour.g, 5, 0, 255},
    {"Marker blue", "Marker", "Colour", MenuKind::Colour, &g_cfg.colour.b, 5, 0, 255},
    {"Marker opacity", "Marker", "Colour", MenuKind::Colour, &g_cfg.colour.a, 5, 0, 255},
    {"Bullet tracers", "Tracer", "Enabled", MenuKind::Toggle, &g_cfg.tracer},
    {"Other players' tracers", "Tracer", "Others", MenuKind::Toggle, &g_cfg.tracerOthers},
    {"Tracer thickness (m)", "Tracer", "Radius", MenuKind::Float, &g_cfg.tracerRadius, 0.005f, 0.005f, 0.1f},
    {"Tracer lifetime (ms)", "Tracer", "TimeMs", MenuKind::Int, &g_cfg.tracerMs, 50, 50, 2000},
    {"Tracer opacity", "Tracer", "Alpha", MenuKind::Byte, &g_cfg.tracerAlpha, 5, 0, 255},
    {"Weapon recoil", "Recoil", "Enabled", MenuKind::Toggle, &g_cfg.recoil},
    {"Recoil strength", "Recoil", "Strength", MenuKind::Float, &g_cfg.recoilStrength, 0.1f, 0, 3},
    {"Sideways amount", "Recoil", "Sideways", MenuKind::Float, &g_cfg.recoilSideways, 0.025f, 0, 0.5f},
    {"Recovery speed", "Recoil", "Recovery", MenuKind::Float, &g_cfg.recoilRecovery, 1, 8, 30},
};
constexpr int kMenuCount = sizeof(g_menuItems) / sizeof(g_menuItems[0]);
struct Menu {
    bool open = false;
    bool saveFailed = false;
    int row = 0;
    bool capture = false;
    uint8_t* lockedPad = nullptr;
    bool ownsControlBit = false;
    MenuKeys keys;
    MenuEscapeGate escape;
    bool escapePressed=false;
    bool resetNotice=false;
} g_menu;

void MenuValue(const MenuItem& item, char* out, size_t size, bool storage = false) {
    switch (item.kind) {
    case MenuKind::Toggle:
        snprintf(out, size, "%s", *static_cast<const bool*>(item.value) ? (storage ? "1" : "On") : (storage ? "0" : "Off")); break;
    case MenuKind::Origin:
        snprintf(out, size, "%s", *static_cast<const bool*>(item.value) ? "Muzzle" : "Origin"); break;
    case MenuKind::Milliseconds:
        snprintf(out, size, "%.0f", *static_cast<const float*>(item.value) * 1000); break;
    case MenuKind::Float:
        snprintf(out, size, "%.4g", *static_cast<const float*>(item.value)); break;
    case MenuKind::Int:
        snprintf(out, size, "%u", *static_cast<const unsigned*>(item.value)); break;
    case MenuKind::Colour:
        if (storage) {
            snprintf(out, size, "%02X%02X%02X%02X", g_cfg.colour.r, g_cfg.colour.g, g_cfg.colour.b, g_cfg.colour.a);
            break;
        }
        [[fallthrough]];
    case MenuKind::Byte:
        snprintf(out, size, "%u", *static_cast<const uint8_t*>(item.value)); break;
    case MenuKind::Key: {
        const int key = *static_cast<const int*>(item.value);
        if (storage) { snprintf(out, size, "%d", key); break; }
        if (key >= 1 && key <= 6) { snprintf(out, size, "Mouse %d", key); break; }
        UINT scan = MapVirtualKeyA(static_cast<UINT>(key), MAPVK_VK_TO_VSC);
        if (key >= VK_PRIOR && key <= VK_DOWN) scan |= 0x100;
        if (!GetKeyNameTextA(static_cast<LONG>(scan << 16), out, static_cast<int>(size))) snprintf(out, size, "Key %d", key);
        break;
    }
    }
}

void SaveMenuSettings() {
    bool failed = false;
    for (auto& item : g_menuItems) {
        if (!item.dirty) continue;
        char value[64];
        MenuValue(item, value, sizeof value, true);
        if (WritePrivateProfileStringA(item.section, item.key, value, ".\\aimfix.ini")) item.dirty = false;
        else { failed = true; Log("menu: failed to save %s/%s (error %lu)", item.section, item.key, GetLastError()); }
    }
    if(!WritePrivateProfileStringA("Debug","Enabled",g_cfg.debug?"1":"0",".\\aimfix.ini"))failed=true;
    g_menu.saveFailed = failed;
}

void CloseMenu() {
    Log("menu: closed");
    if (g_menu.lockedPad && g_menu.ownsControlBit) {
        // Bit 1 is unused by GTA. Preserve every control lock owned by other mods/the game.
        *reinterpret_cast<uint16_t*>(g_menu.lockedPad + 0x10E) &= static_cast<uint16_t>(~2u);
    }
    g_menu.lockedPad = nullptr;
    g_menu.ownsControlBit = false;
    g_menu.open = false;
    g_menu.capture = false;
    SaveMenuSettings();
}

void AdjustMenuItem(int direction) {
    auto& item = g_menuItems[g_menu.row];
    switch (item.kind) {
    case MenuKind::Key: g_menu.capture = true; return;
    case MenuKind::Toggle:
    case MenuKind::Origin: *static_cast<bool*>(item.value) = !*static_cast<bool*>(item.value); break;
    case MenuKind::Float:
    case MenuKind::Milliseconds: {
        auto& value = *static_cast<float*>(item.value);
        value = Clamp(value + direction * item.step, item.min, item.max);
        // Keep screen-size bounds valid without silently altering a different menu item.
        if (item.value == &g_cfg.minPx) value = Clamp(value, item.min, g_cfg.maxPx);
        if (item.value == &g_cfg.maxPx) value = Clamp(value, g_cfg.minPx, item.max);
        break;
    }
    case MenuKind::Int: {
        auto& value = *static_cast<unsigned*>(item.value);
        value = static_cast<unsigned>(Clamp(static_cast<float>(value) + direction * item.step, item.min, item.max)); break;
    }
    case MenuKind::Byte:
    case MenuKind::Colour: {
        auto& value = *static_cast<uint8_t*>(item.value);
        value = static_cast<uint8_t>(Clamp(value + direction * item.step, item.min, item.max)); break;
    }
    }
    item.dirty = true;
}

void ResetMenuSettings() {
    ResetRecoil();
    g_cfg=Settings{};
    for(auto& item:g_menuItems)item.dirty=true;
    g_menu.capture=false;g_menu.resetNotice=true;
    g_lean=0;g_marker.alpha=0;g_markerShown=false;
    Log("menu: defaults restored");
}

using MenuFrontendFn=int(__thiscall*)(void*);
MenuFrontendFn g_menuFrontend=nullptr;
void ClearGameEscape() {
    for(uintptr_t state:{uintptr_t{0xB72CB0},uintptr_t{0xB72F20},uintptr_t{0xB73190}}) {
        *reinterpret_cast<int16_t*>(state+0x218)=0;
        *reinterpret_cast<int16_t*>(state+0x18+VK_ESCAPE*2)=0;
    }
}
int __fastcall MenuFrontendHook(void* menu,void*) {
    bool suppress=false;
    const bool down=g_menu.escapePressed || (GetAsyncKeyState(VK_ESCAPE)&0x8000)!=0;
    g_menu.escapePressed=false;
    const auto action=g_menu.escape.Update(g_menu.open,g_menu.capture,down,suppress);
    if(action==MenuEscapeAction::CancelBinding)g_menu.capture=false;
    if(action==MenuEscapeAction::Close)CloseMenu();
    if(suppress)ClearGameEscape();
    return g_menuFrontend(menu);
}

bool UiWantsTextInput();
void UiResetInput();

void UpdateMenu() {
    bool now[256] {};
    for (int key = 1; key < 255; ++key) now[key] = (GetAsyncKeyState(key) & 0x8000) != 0;
    g_menu.keys.Update(now);
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    uint8_t* ped = FindPlayerPed(0);
    const bool available = process == GetCurrentProcessId() && ped &&
        *reinterpret_cast<const float*>(ped + 0x540) > 0 &&
        !*reinterpret_cast<const bool*>(0xB7CB48) && !*reinterpret_cast<const bool*>(0xB7CB49) &&
        !*reinterpret_cast<const bool*>(0xBA67A4);
    if (!available) { if (g_menu.open) CloseMenu(); return; }
    const auto& pressed = g_menu.keys.pressed;
    if (pressed[VK_F9]) {
        if (g_menu.open) { CloseMenu(); return; }
        const auto getPad = reinterpret_cast<uint8_t*(__cdecl*)(int)>(0x53FB70);
        g_menu.lockedPad = getPad(0);
        if (!g_menu.lockedPad) return;
        auto& controls = *reinterpret_cast<uint16_t*>(g_menu.lockedPad + 0x10E);
        // Avoid opening over cutscenes, scripted input locks or another menu.
        if (controls) { g_menu.lockedPad = nullptr; return; }
        g_menu.ownsControlBit = true;
        controls |= 2;
        ResetRecoil();
        g_menu.open = true;
        UiResetInput();
        Log("menu: opened");
        g_lean = 0.0f;
        RestoreLeanCamera();
        return;
    }
    if (!g_menu.open) return;
    if (g_menu.capture) {
        auto& item = g_menuItems[g_menu.row];
        const int other = item.value == &g_cfg.leanLeft ? g_cfg.leanRight : g_cfg.leanLeft;
        for (int key = 1; key < 255; ++key) {
            if (pressed[key] && MenuBindingAllowed(key, other)) {
                *static_cast<int*>(item.value) = key;
                item.dirty = true;
                g_menu.capture = false;
                break;
            }
        }
        return;
    }
    if (UiWantsTextInput()) return;
    if (pressed[VK_TAB]) g_menu.row = kMenuGroupStarts[MenuRow(MenuGroup(g_menu.row), now[VK_SHIFT] ? -1 : 1, kMenuGroupCount)];
    if (pressed[VK_UP]) g_menu.row = MenuGroupMove(g_menu.row, -1);
    if (pressed[VK_DOWN]) g_menu.row = MenuGroupMove(g_menu.row, 1);
    if (pressed[VK_LEFT]) AdjustMenuItem(-1);
    if (pressed[VK_RIGHT] || pressed[VK_RETURN]) AdjustMenuItem(1);
}

#include "menu_imgui.h"
