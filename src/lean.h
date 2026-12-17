#pragma once
// GTA SA 1.0 US call sites verified against Plugin-SDK and gta-reversed.
// UltimateFP owns first-person posing; only third-person on-foot aiming is modified here.
using LeanMethod = void(__thiscall*)(void*);
using UfpIsFirstPerson = bool(__cdecl*)();
float g_lean = 0.0f;
LeanMethod g_camProcess = nullptr;
LeanMethod g_boneUpdate[3] {};

bool UltimateFirstPerson() {
    static HMODULE previous = nullptr;
    static UfpIsFirstPerson isFirstPerson = nullptr;
    HMODULE module = GetModuleHandleA("UltimateFP_SA.asi");
    if (module != previous) {
        previous = module;
        isFirstPerson = module ? reinterpret_cast<UfpIsFirstPerson>(GetProcAddress(module, "UltimateFP_IsFirstPerson")) : nullptr;
        Log("lean: UltimateFP %s", !module ? "unloaded" : (isFirstPerson ? "API connected" : "API missing; third-person lean disabled"));
    }
    return module && (!isFirstPerson || isFirstPerson());
}

bool LeanAllowed(uint8_t* ped) {
    if (!g_cfg.lean || !ped || UltimateFirstPerson()) return false;
    if (CameraMode() != 53 || *reinterpret_cast<const uint8_t*>(kPlayerInFocus) != 0) return false;
    if (*reinterpret_cast<const float*>(ped + 0x540) <= 0.0f) return false;
    if (ped[0x46D] & 7) return false;  // in vehicle, airborne or landing
    if (*reinterpret_cast<const bool*>(0xB7CB48) || *reinterpret_cast<const bool*>(0xB7CB49) ||
        *reinterpret_cast<const bool*>(0xBA67A4)) return false;  // pause/menu
    const auto getPad = reinterpret_cast<uint8_t*(__cdecl*)(int)>(0x53FB70);
    const uint8_t* pad = getPad(0);
    if (!pad || *reinterpret_cast<const uint16_t*>(pad + 0x10E)) return false;
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

void PoseLean(uint8_t* ped) {
    if (ped != FindPlayerPed(0) || !LeanAllowed(ped) || std::fabs(g_lean) < 0.0001f) return;
    void* clump = *reinterpret_cast<void**>(ped + 0x18);
    auto* world = *reinterpret_cast<LeanMatrix**>(ped + 0x14);
    if (!clump || !world) return;
    const auto hierarchyForClump = reinterpret_cast<LeanHierarchy*(__cdecl*)(void*)>(0x734A40);
    LeanHierarchy* h = hierarchyForClump(clump);
    if (!h || !h->matrices || !h->nodes || h->count < 1 || h->count > 128) return;
    const float len = Length(world->forward);
    if (len < 0.001f) return;
    const CVector axis = Mul(world->forward, 1.0f / len);
    ApplyLeanPose(*h, axis, g_lean * g_cfg.leanBody * 0.01745329252f);
}

template <int Index>
void __fastcall LeanBoneHook(void* ped, void*) {
    g_boneUpdate[Index](ped);
    // Each call rebuilds the world-space skin matrices, so this cannot accumulate.
    PoseLean(static_cast<uint8_t*>(ped));
}

struct LeanCameraState {
    uint8_t* cam = nullptr;
    CVector source {}, up {}, modifiedSource {}, modifiedUp {};
} g_leanCamera;

bool SameVector(const CVector& a, const CVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// Undo only values we still own, before the next camera simulation reads its previous state.
void RestoreLeanCamera() {
    if (!g_leanCamera.cam) return;
    auto& source = *reinterpret_cast<CVector*>(g_leanCamera.cam + 0x19C);
    auto& up = *reinterpret_cast<CVector*>(g_leanCamera.cam + 0x1B4);
    if (SameVector(source, g_leanCamera.modifiedSource)) source = g_leanCamera.source;
    if (SameVector(up, g_leanCamera.modifiedUp)) up = g_leanCamera.up;
    g_leanCamera.cam = nullptr;
}

float ClearLeanFraction(const CVector& from, const CVector& to, void* ped) {
    const float distance = Length(Sub(to, from));
    if (distance < 0.001f) return 1.0f;
    CColPoint col;
    if (!ShotLineOfSight(from, to, col, ped)) return 1.0f;
    return Clamp((Length(Sub(col.point, from)) - 0.10f) / distance, 0.0f, 1.0f);
}

#include "recoil.h"

void __fastcall LeanCameraHook(void* camera, void*) {
    RestoreLeanCamera();
    UpdateRecoilCamera(camera);
    g_camProcess(camera);
    uint8_t* ped = FindPlayerPed(0);
    if (!LeanAllowed(ped)) { g_lean = 0.0f; return; }
    const auto* active = reinterpret_cast<const uint8_t*>(kTheCamera);
    if (camera != active + kCams + active[kCamActive] * kCamSize) return;
    const int direction = ((GetAsyncKeyState(g_cfg.leanRight) & 0x8000) != 0) -
                          ((GetAsyncKeyState(g_cfg.leanLeft) & 0x8000) != 0);
    const float dt = *reinterpret_cast<const float*>(0xB7CB5C) / 50.0f;
    g_lean = SmoothLean(g_lean, static_cast<float>(direction), g_cfg.leanTime, dt);
    if (std::fabs(g_lean) < 0.0001f) { g_lean = 0.0f; return; }
    auto* cam = static_cast<uint8_t*>(camera);
    const CVector front = *reinterpret_cast<CVector*>(cam + 0x190);
    auto& source = *reinterpret_cast<CVector*>(cam + 0x19C);
    auto& up = *reinterpret_cast<CVector*>(cam + 0x1B4);
    CVector right = Cross(front, up);
    const float len = Length(right);
    if (len < 0.001f) { g_lean = 0.0f; return; }
    right = Mul(right, 1.0f / len);
    // Conservative head sweep plus camera clearance; the ped's collision and feet stay put.
    auto* world = *reinterpret_cast<LeanMatrix**>(ped + 0x14);
    float clearance = 1.0f;
    if (world) {
        const CVector head = Add(world->pos, CVector{0.0f, 0.0f, 1.55f});
        const CVector bodyRight = world->right;
        const float reach = std::sin(g_lean * g_cfg.leanBody * 0.01745329252f) * 0.8f;
        clearance = ClearLeanFraction(head, Add(head, Mul(bodyRight, reach)), ped);
    }
    const CVector offset = Mul(right, g_lean * g_cfg.leanCamera);
    const float cameraClearance = ClearLeanFraction(source, Add(source, offset), ped);
    if (cameraClearance < clearance) clearance = cameraClearance;
    g_lean *= clearance;
    g_leanCamera.cam = cam;
    g_leanCamera.source = source;
    g_leanCamera.up = up;
    source = Add(source, Mul(right, g_lean * g_cfg.leanCamera));
    const float frontLen = Length(front);
    if (frontLen > 0.001f) up = Rotate(up, Mul(front, 1.0f / frontLen), g_lean * g_cfg.leanRoll * 0.01745329252f);
    g_leanCamera.modifiedSource = source;
    g_leanCamera.modifiedUp = up;
}

uintptr_t RedirectCall(uintptr_t site, void* hook, const char* name);
void InstallLeanHooks() {
    static bool tried = false;
    if (tried) return;
    tried = true;
    // CCam::Process in CCamera::Process; UpdateRpHAnim in the two bone getters and PreRender.
    const uintptr_t sites[] = {0x52B90A, 0x5E01DE, 0x5E429E, 0x5E6664};
    void* hooks[] = {reinterpret_cast<void*>(&LeanCameraHook), reinterpret_cast<void*>(&LeanBoneHook<0>),
                    reinterpret_cast<void*>(&LeanBoneHook<1>), reinterpret_cast<void*>(&LeanBoneHook<2>)};
    for (uintptr_t site : sites) {
        if (*reinterpret_cast<const uint8_t*>(site) != 0xE8) {
            Log("lean: unsupported call at 0x%X; disabled", static_cast<unsigned>(site));
            g_cfg.lean = false;
            return;
        }
    }
    // Called by the HUD on the game thread, so no camera/bone call can run mid-install.
    g_camProcess = reinterpret_cast<LeanMethod>(RedirectCall(sites[0], hooks[0], "lean camera"));
    for (int i = 0; i < 3; ++i)
        g_boneUpdate[i] = reinterpret_cast<LeanMethod>(RedirectCall(sites[i+1], hooks[i+1], "lean bones"));
    Log("lean: hold keys %d / %d; UltimateFP first-person lean takes priority", g_cfg.leanLeft, g_cfg.leanRight);
}
