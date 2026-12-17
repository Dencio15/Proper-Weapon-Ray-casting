#pragma once
#include "recoil_math.h"
uintptr_t RedirectCall(uintptr_t site,void* hook,const char* name);
RecoilSpring g_recoilPitch,g_recoilYaw;
SprayPattern g_spray;
uint8_t* g_recoilCamera=nullptr;
float g_recoilAppliedPitch=0,g_recoilAppliedYaw=0;
int g_recoilWeapon=-1;
uint32_t g_recoilSeed=0x9E3779B9;
using RecoilRandomFn=int(__cdecl*)();
RecoilRandomFn g_recoilRandom[2]{};
bool g_recoilHooks=false;

bool RecoilAllowed(uint8_t* ped) {
    if(!g_cfg.recoil || !g_camProcess || !g_recoilHooks || !ped || ped!=FindPlayerPed(0) || UltimateFirstPerson())return false;
    if(CameraMode()!=53 && CameraMode()!=65)return false;
    if(*reinterpret_cast<const float*>(ped+0x540)<=0 || (ped[0x46D]&7))return false;
    if(*reinterpret_cast<const bool*>(0xB7CB48) || *reinterpret_cast<const bool*>(0xB7CB49) || *reinterpret_cast<const bool*>(0xBA67A4))return false;
    const int slot=static_cast<int8_t>(ped[kPedActiveSlot]);
    return slot>=0 && slot<13 && WeaponRecoilDegrees(*reinterpret_cast<int*>(ped+kPedWeapons+slot*0x1C))>0;
}
void ResetRecoil() {
    if(g_recoilCamera) {
        *reinterpret_cast<float*>(g_recoilCamera+0xAC)-=g_recoilAppliedPitch;
        *reinterpret_cast<float*>(g_recoilCamera+0xBC)-=g_recoilAppliedYaw;
    }
    g_recoilCamera=nullptr;g_recoilAppliedPitch=0;g_recoilAppliedYaw=0;
    g_recoilPitch={};g_recoilYaw={};g_recoilWeapon=-1;g_spray={};
}
void UpdateRecoilCamera(void* camera) {
    const auto* active=reinterpret_cast<const uint8_t*>(kTheCamera);
    if(camera!=active+kCams+active[kCamActive]*kCamSize)return;
    auto* ped=FindPlayerPed(0);
    const auto getPad=reinterpret_cast<uint8_t*(__cdecl*)(int)>(0x53FB70);
    const auto* pad=getPad(0);
    if(!RecoilAllowed(ped) || !pad || *reinterpret_cast<const uint16_t*>(pad+0x10E)){ResetRecoil();return;}
    const int type=*reinterpret_cast<const int*>(ped+kPedWeapons+static_cast<int8_t>(ped[kPedActiveSlot])*0x1C);
    if((g_recoilCamera && g_recoilCamera!=camera) || (g_recoilWeapon!=-1 && type!=g_recoilWeapon))ResetRecoil();
    g_recoilWeapon=type;g_recoilCamera=static_cast<uint8_t*>(camera);
    const float dt=*reinterpret_cast<const float*>(0xB7CB5C)/50.0f;
    g_spray.Step(dt,g_cfg.recoilRecovery);
    g_recoilPitch.Step(dt,g_cfg.recoilRecovery);g_recoilYaw.Step(dt,g_cfg.recoilRecovery);
    constexpr float radians=0.01745329252f;
    const float pitch=g_cfg.patternRecoil?g_spray.pitch*0.01745329252f:Clamp(g_recoilPitch.position,g_cfg.recoilMode==2?-8.0f:0.0f,8)*radians;
    const float yaw=g_cfg.patternRecoil?g_spray.yaw*0.01745329252f:Clamp(g_recoilYaw.position,-2,2)*radians;
    auto& vertical=*reinterpret_cast<float*>(g_recoilCamera+0xAC);
    auto& horizontal=*reinterpret_cast<float*>(g_recoilCamera+0xBC);
    const float next=Clamp(vertical+pitch-g_recoilAppliedPitch,-1.45f,1.45f);
    g_recoilAppliedPitch+=next-vertical;vertical=next;
    horizontal+=yaw-g_recoilAppliedYaw;g_recoilAppliedYaw=yaw;
}

void NotifyAimedShot(uint8_t* shooter) {
    if(!RecoilAllowed(shooter))return;
        const int slot=static_cast<int8_t>(shooter[kPedActiveSlot]);
        const int type=*reinterpret_cast<const int*>(shooter+kPedWeapons+slot*0x1C);
        if(g_recoilWeapon!=-1 && g_recoilWeapon!=type)ResetRecoil();
        g_recoilWeapon=type;
        const bool crouched=(*reinterpret_cast<const uint32_t*>(shooter+0x46C)&0x04000000)!=0;
        const float kick=WeaponRecoilDegrees(type)*g_cfg.recoilStrength*(crouched?0.7f:1.0f);
        if(g_cfg.patternRecoil) {
            g_spray.Fire(kick,g_cfg.recoilSideways*3.0f);
            return;
        }
        g_recoilSeed^=g_recoilSeed<<13;g_recoilSeed^=g_recoilSeed>>17;g_recoilSeed^=g_recoilSeed<<5;
        float sideways=(static_cast<float>(g_recoilSeed&65535)/32767.5f-1)*g_cfg.recoilSideways;
        float vertical=kick;
        if(g_cfg.recoilMode==1)sideways=0;
        if(g_cfg.recoilMode==2 && (g_recoilSeed&0x10000))vertical=-vertical;
        g_recoilPitch.Kick(vertical,g_cfg.recoilRecovery);
        g_recoilYaw.Kick(kick*sideways,g_cfg.recoilRecovery);

    static unsigned shots=0;
    if(shots++<5)Log("recoil: normal aimed shot queued (weapon %d)",g_recoilWeapon);
}
template<int Axis> int __cdecl RecoilRandom(uint8_t* shooter) {
    const int original=g_recoilRandom[Axis]();
    if(!RecoilAllowed(shooter))return original;
    if constexpr(Axis==1)NotifyAimedShot(shooter);
    return 64;
}
const void* const g_recoilHorizontal=reinterpret_cast<void*>(&RecoilRandom<0>);
const void* const g_recoilVertical=reinterpret_cast<void*>(&RecoilRandom<1>);
// EDI is the firing ped at these two feedback call sites, after all pellet raycasts.
__declspec(naked) void RecoilHorizontalStub() {
    __asm { push edi
        call dword ptr [g_recoilHorizontal]
        add esp,4
        ret }
}
__declspec(naked) void RecoilVerticalStub() {
    __asm { push edi
        call dword ptr [g_recoilVertical]
        add esp,4
        ret }
}
void InstallRecoilHooks() {
    const uintptr_t sites[]={0x741EA9,0x741ED7};
    for(auto site:sites) {
        if(*reinterpret_cast<const uint8_t*>(site)!=0xE8 || site+5+*reinterpret_cast<const int32_t*>(site+1)!=0x821B1E) {
            Log("recoil: feedback call modified or unsupported; keeping native recoil");return;
        }
    }
    g_recoilRandom[0]=reinterpret_cast<RecoilRandomFn>(RedirectCall(sites[0],reinterpret_cast<void*>(&RecoilHorizontalStub),"recoil horizontal"));
    g_recoilRandom[1]=reinterpret_cast<RecoilRandomFn>(RedirectCall(sites[1],reinterpret_cast<void*>(&RecoilVerticalStub),"recoil vertical"));
    g_recoilHooks=g_recoilRandom[0] && g_recoilRandom[1];
}
