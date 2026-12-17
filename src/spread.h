#pragma once
// Inspired by the recovered spreadfix radial sampling; never changes remote shots.
void __cdecl AdjustLocalSpread(float* radius,uint8_t* ped) {
    if(!radius || ped!=FindPlayerPed(0) || UltimateFirstPerson() || !g_cfg.spreadMode)return;
    if(g_cfg.spreadMode==2){*radius=0;return;}
    static uint32_t seed=0xA31F974Du;
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
    const float unit=static_cast<float>(seed&65535u)/65535.0f;
    *radius *= std::sqrt(unit)*g_cfg.spreadScale;
}
const float* const g_nativeSpreadAngle=reinterpret_cast<float*>(0x8D6118);
uintptr_t g_spreadResume=0x74059B;
__declspec(naked) void SpreadStub() {
    __asm {
        push eax
        mov eax,dword ptr [g_nativeSpreadAngle]
        fmul dword ptr [eax]
        pop eax
        pushfd
        pushad
        sub esp,108
        fnsave [esp]
        lea eax,[esp+172]
        push ebp
        push eax
        call AdjustLocalSpread
        add esp,8
        frstor [esp]
        add esp,108
        popad
        popfd
        jmp dword ptr [g_spreadResume]
    }
}
void InstallSpreadHook() {
    auto* site=reinterpret_cast<uint8_t*>(0x740595);
    const uint8_t expected[]={0xD8,0x0D,0x18,0x61,0x8D,0x00};
    if(std::memcmp(site,expected,6)){Log("spread: incompatible patch at 0x740595; disabled");return;}
    DWORD old;
    if(!VirtualProtect(site,6,PAGE_EXECUTE_READWRITE,&old)){Log("spread: cannot change protection");return;}
    site[0]=0xE9;const int32_t relative=static_cast<int32_t>(reinterpret_cast<uintptr_t>(&SpreadStub)-0x74059A);
    std::memcpy(site+1,&relative,4);site[5]=0x90;
    DWORD ignored;VirtualProtect(site,6,old,&ignored);FlushInstructionCache(GetCurrentProcess(),site,6);
    Log("spread: local-player hook installed; mode %d, scale %.2f",g_cfg.spreadMode,g_cfg.spreadScale);
}
