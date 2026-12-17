#pragma once

// RenderWare layouts and entry points are for GTA SA 1.0 US (Plugin-SDK).
// The preview owns its clumps and skeleton; a DirectX-only renderer keeps them out of the game world.
struct CjTriangle {uint16_t index[3],material;};
struct CjMaterial {void* texture;CRGBA colour;};
struct CjMorph {void* geometry;float sphere[4];CVector* vertices;CVector* normals;};
struct CjGeometry {
    uint8_t object[8];uint32_t flags;uint16_t locked;int16_t refs;
    int triangles,vertices,morphs,uvSets;
    CjMaterial** materials;int materialCount,materialSpace;
    CjTriangle* faces;CRGBA* prelit;float* uv[8];void* mesh;void* resource;CjMorph* morph;
};
static_assert(offsetof(CjGeometry,faces)==0x2C && offsetof(CjGeometry,morph)==0x5C,"RW geometry layout");
struct CjTexture {void* source;IDirect3DTexture9* texture;};
struct CjMesh {void* atomic;CjGeometry* geometry;const float* weights;const uint32_t* indices;const LeanMatrix* bind;int bones;std::vector<CVector> positions;};
struct CjPreview {
    void* clump=nullptr;void* weapon=nullptr;uint8_t* fire=nullptr;LeanHierarchy* hierarchy=nullptr;
    IDirect3DTexture9* image=nullptr;IDirect3DSurface9* depth=nullptr;
    int weaponType=-1;ULONGLONG last=0;float lean=0;
    CVector fireOffset{};ImVec2 muzzle{0.7f,0.5f};float fireTime=0;float framingHeight=0,framingZ=0;
    std::vector<CjMesh> meshes;std::vector<CjTexture> textures;
} g_cj;

const auto CjFrameTransform=reinterpret_cast<void*(__cdecl*)(void*,const LeanMatrix*,int)>(0x7F0F70);
const auto CjClumpDestroy=reinterpret_cast<int(__cdecl*)(void*)>(0x74A310);
const auto CjGetHierarchy=reinterpret_cast<LeanHierarchy*(__cdecl*)(void*)>(0x734B10);
const auto CjForAtomics=reinterpret_cast<void*(__cdecl*)(void*,void*(__cdecl*)(void*,void*),void*)>(0x749B70);

LeanMatrix CjIdentity() {return {{1,0,0},3,{0,1,0},0,{0,0,1},0,{0,0,0},0};}

void* __cdecl CjAtomic(void* atomic,void* hierarchy) {
    if(hierarchy)reinterpret_cast<void*(__cdecl*)(void*,void*)>(0x7C7520)(atomic,hierarchy);
    return atomic;
}

void ReleaseCjPreview() {
    if(g_cj.image)g_cj.image->Release();if(g_cj.depth)g_cj.depth->Release();
    for(auto& texture:g_cj.textures)if(texture.texture)texture.texture->Release();
    if(g_cj.weapon) {
        if(*static_cast<uint8_t*>(g_cj.weapon)==2)CjClumpDestroy(g_cj.weapon);
        else {
            void* frame=*reinterpret_cast<void**>(static_cast<uint8_t*>(g_cj.weapon)+4);
            reinterpret_cast<int(__cdecl*)(void*)>(0x749DC0)(g_cj.weapon);
            if(frame)reinterpret_cast<int(__cdecl*)(void*)>(0x7F05A0)(frame);
        }
    }
    if(g_cj.clump)CjClumpDestroy(g_cj.clump);
    g_cj={};
}

bool CjAnimationAvailable(int group,int id) {
    const int count=*reinterpret_cast<const int*>(0xB4EA28);
    auto* groups=*reinterpret_cast<uint8_t**>(0xB4EA34);
    if(!groups || group<0 || group>=count)return false;
    const auto* entry=groups+group*0x14;
    const auto* block=*reinterpret_cast<uint8_t*const*>(entry);
    const int first=*reinterpret_cast<const int*>(entry+0xC),number=*reinterpret_cast<const int*>(entry+8);
    return block && block[0x10] && *reinterpret_cast<void*const*>(entry+4) && id>=first && id<first+number;
}

void CjSetAnimationTime(float time) {
    if(g_cj.fire)reinterpret_cast<void(__thiscall*)(void*,float)>(0x4CEA80)(g_cj.fire,time);
}

bool InitCjPreview() {
    if(g_cj.clump)return true;
    uint8_t* ped=FindPlayerPed(0);if(!ped)return false;
    void* source=*reinterpret_cast<void**>(ped+0x18);
    if(!source || *static_cast<uint8_t*>(source)!=2)return false;
    g_cj.clump=reinterpret_cast<void*(__cdecl*)(void*)>(0x749F70)(source);
    if(!g_cj.clump)return false;
    g_cj.hierarchy=CjGetHierarchy(g_cj.clump);
    if(!g_cj.hierarchy || g_cj.hierarchy==CjGetHierarchy(source) ||
       g_cj.hierarchy->count<1 || g_cj.hierarchy->count>128 || !g_cj.hierarchy->matrices || !g_cj.hierarchy->nodes) {
        Log("preview: clone has no independent skeleton");ReleaseCjPreview();return false;
    }
    // Match CClumpModelInfo::CreateInstance: a cloned hierarchy needs its own RW
    // bind-pose animation before GTA's animation plugin can update its matrices.
    void* bindPose=reinterpret_cast<void*(__cdecl*)(void*)>(0x4D60E0)(g_cj.hierarchy);
    void* interpolator=*reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(g_cj.hierarchy)+0x20);
    if(!bindPose || !interpolator || !reinterpret_cast<int(__cdecl*)(void*,void*)>(0x7CD5A0)(interpolator,bindPose)) {
        Log("preview: unable to initialize bind-pose interpolator");ReleaseCjPreview();return false;
    }
    g_cj.hierarchy->flags=0x3000;
    CjForAtomics(g_cj.clump,&CjAtomic,g_cj.hierarchy);
    const LeanMatrix identity=CjIdentity();
    void* frame=*reinterpret_cast<void**>(static_cast<uint8_t*>(g_cj.clump)+4);
    CjFrameTransform(frame,&identity,0);
    if(!reinterpret_cast<bool(__cdecl*)(void*)>(0x4D6760)(g_cj.clump))reinterpret_cast<void(__cdecl*)(void*)>(0x4D6720)(g_cj.clump);
    reinterpret_cast<void(__cdecl*)(void*)>(0x4D6C00)(g_cj.clump);
    const auto animation=reinterpret_cast<uint8_t*(__cdecl*)(void*,int,int)>(0x4D3AA0);
    if(CjAnimationAvailable(0,3))animation(g_cj.clump,0,3);
    const int slot=static_cast<int8_t>(ped[kPedActiveSlot]);
    g_cj.weaponType=slot>=0 && slot<13?*reinterpret_cast<const int*>(ped+kPedWeapons+slot*0x1C):0;
    const uint8_t* info=GetWeaponInfo(g_cj.weaponType,GetWeaponSkill(ped,g_cj.weaponType));
    void* weapon=*reinterpret_cast<void**>(ped+0x4F4);
    void* fallbackWeapon=nullptr;
    if(!info || *reinterpret_cast<const int*>(info)!=1 || !weapon) {
        // Supply a preview-only pistol when the real player is unarmed. No inventory changes.
        g_cj.weaponType=22;info=GetWeaponInfo(22,1);
        const int animBlock=reinterpret_cast<int(__cdecl*)(const char*)>(0x4D3990)("colt45");
        reinterpret_cast<void(__cdecl*)(int,int)>(0x4087E0)(346,2);
        if(animBlock>=0)reinterpret_cast<void(__cdecl*)(int,int)>(0x4087E0)(25575+animBlock,2);
        reinterpret_cast<void(__cdecl*)(bool)>(0x40EA10)(false);
        auto** models=*reinterpret_cast<uint8_t***>(0x40CD67);
        if(models && models[346] && *reinterpret_cast<void**>(models[346]+0x1C))
            fallbackWeapon=reinterpret_cast<void*(__thiscall*)(void*)>(0x4C5140)(models[346]);
        weapon=fallbackWeapon;
        reinterpret_cast<void(__cdecl*)(int)>(0x409C10)(346);
        if(animBlock>=0)reinterpret_cast<void(__cdecl*)(int)>(0x409C10)(25575+animBlock);
    }
    if(info)g_cj.fireOffset=*reinterpret_cast<const CVector*>(info+0x24);
    const int group=info?*reinterpret_cast<const int*>(info+0x1C):-1;
    if(info && CjAnimationAvailable(group,224)) {
        g_cj.fire=animation(g_cj.clump,group,224);
        if(g_cj.fire) {
            *reinterpret_cast<float*>(g_cj.fire+0x18)=1;
            *reinterpret_cast<float*>(g_cj.fire+0x1C)=0;
            *reinterpret_cast<uint16_t*>(g_cj.fire+0x2E)|=0x2003;
        }
    }
    if(weapon) {
        const int type=*static_cast<uint8_t*>(weapon);
        if(type==2)g_cj.weapon=reinterpret_cast<void*(__cdecl*)(void*)>(0x749F70)(weapon);
        else if(type==1)g_cj.weapon=reinterpret_cast<void*(__cdecl*)(void*)>(0x749E60)(weapon);
        if(g_cj.weapon && type==1) {
            void* weaponFrame=reinterpret_cast<void*(__cdecl*)()>(0x7F0410)();
            if(weaponFrame)reinterpret_cast<void(__cdecl*)(void*,void*)>(0x804EF0)(g_cj.weapon,weaponFrame);
            else {reinterpret_cast<int(__cdecl*)(void*)>(0x749DC0)(g_cj.weapon);g_cj.weapon=nullptr;}
        }
        if(g_cj.weapon) {
            if(type==2)CjForAtomics(g_cj.weapon,&CjAtomic,nullptr);
            else CjAtomic(g_cj.weapon,nullptr);
        }
    }
    if(fallbackWeapon)CjClumpDestroy(fallbackWeapon);
    g_cj.last=GetTickCount64();Log("preview: private CJ skeleton initialized; weapon %d, firing animation %s",g_cj.weaponType,g_cj.fire?"available":"not loaded");return true;
}

void PrepareCjPreview(IDirect3DDevice9* device) {
    if(!g_menu.open || g_menu.row>=9 || !device || device->TestCooperativeLevel()!=D3D_OK)return;
    if(!InitCjPreview())return;
    const ULONGLONG now=GetTickCount64();const float dt=Clamp(static_cast<float>(now-g_cj.last)/1000,0,0.1f);g_cj.last=now;
    const bool aiming=g_menu.row>=7;
    const float target=g_cfg.lean?static_cast<float>(g_preview.direction):0;
    g_cj.lean=SmoothLean(g_cj.lean,target,g_cfg.leanTime,dt);
    LeanMatrix root=CjIdentity();
    if(aiming){root.right={0,-1,0};root.forward={1,0,0};}
    void* frame=*reinterpret_cast<void**>(static_cast<uint8_t*>(g_cj.clump)+4);
    CjFrameTransform(frame,&root,0);
    if(g_cj.fire) {
        *reinterpret_cast<float*>(g_cj.fire+0x24)=aiming?1.0f:0.0f;
        if(!aiming)CjSetAnimationTime(0.12f);
    }
    reinterpret_cast<void(__cdecl*)(void*,float,bool)>(0x4D34F0)(g_cj.clump,dt,true);
    reinterpret_cast<void*(__cdecl*)(void*)>(0x7F0990)(frame);
    const auto* interpolation=*reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(g_cj.hierarchy)+0x20);
    if(!interpolation || !*reinterpret_cast<void*const*>(interpolation+0x3C)) {
        Log("preview: interpolator has no matrix callback; skipping unsafe update");return;
    }
    reinterpret_cast<int(__cdecl*)(void*)>(0x7C51D0)(g_cj.hierarchy);
    ApplyLeanPose(*g_cj.hierarchy,root.forward,g_cj.lean*g_cfg.leanBody*0.01745329252f);
    if(g_cj.weapon) {
        const auto index=reinterpret_cast<int(__cdecl*)(void*,int)>(0x7C51A0)(g_cj.hierarchy,24);
        if(index>=0 && index<g_cj.hierarchy->count) {
            void* weaponFrame=*reinterpret_cast<void**>(static_cast<uint8_t*>(g_cj.weapon)+4);
            CjFrameTransform(weaponFrame,&g_cj.hierarchy->matrices[index],0);
        }
    }
    g_cj.fireTime=g_cj.fire?*reinterpret_cast<const float*>(g_cj.fire+0x20):0;
    // Mesh rendering is deliberately handled by DirectX, without changing RW cameras.
}

#include "menu_cj_render.h"

bool DrawCjPreview(ImDrawList* draw,ImVec2 origin,ImVec2 size) {
    if(!g_cj.image)return false;
    const float aspect=768.0f/512.0f;
    float width=size.x,height=width/aspect;
    if(height>size.y){height=size.y;width=height*aspect;}
    const ImVec2 top{origin.x+(size.x-width)*0.5f,origin.y+(size.y-height)*0.5f};
    draw->AddImage(reinterpret_cast<ImTextureID>(g_cj.image),top,{top.x+width,top.y+height});
    if(g_menu.row>=7 && g_menu.row<9 && g_cj.fire && std::fmod(g_cj.fireTime,0.7f)<0.075f) {
        const ImVec2 muzzle{top.x+g_cj.muzzle.x*width,top.y+g_cj.muzzle.y*height};
        const float radius=width*0.016f;
        for(int i=0;i<6;++i) {
            const float angle=i*6.2831853f/6;
            draw->AddLine(muzzle,{muzzle.x+std::cos(angle)*radius,muzzle.y+std::sin(angle)*radius},IM_COL32(255,216,119,230),2);
        }
    }
    return true;
}
