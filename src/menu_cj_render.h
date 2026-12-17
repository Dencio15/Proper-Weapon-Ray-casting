struct CjImage {int flags,width,height,depth,stride;uint8_t* pixels;void* palette;};
IDirect3DTexture9* CjTextureFor(void* source,IDirect3DDevice9* device) {
    if(!source)return nullptr;
    for(const auto& entry:g_cj.textures)if(entry.source==source)return entry.texture;
    void* raster=*static_cast<void**>(source);if(!raster)return nullptr;
    const auto* r=static_cast<uint8_t*>(raster);
    const int width=*reinterpret_cast<const int*>(r+0xC),height=*reinterpret_cast<const int*>(r+0x10);
    if(width<1 || height<1 || width>4096 || height>4096)return nullptr;
    auto* image=reinterpret_cast<CjImage*(__cdecl*)(int,int,int)>(0x8026E0)(width,height,32);
    IDirect3DTexture9* result=nullptr;
    if(image && reinterpret_cast<void*(__cdecl*)(void*)>(0x8027A0)(image) &&
       reinterpret_cast<void*(__cdecl*)(void*,void*)>(0x804250)(image,raster) && image->pixels && image->depth==32 &&
       SUCCEEDED(device->CreateTexture(width,height,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&result,nullptr))) {
        D3DLOCKED_RECT lock{};
        if(SUCCEEDED(result->LockRect(0,&lock,nullptr,0))) {
            for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
                const auto* src=image->pixels+y*image->stride+x*4;
                auto* dst=static_cast<uint8_t*>(lock.pBits)+y*lock.Pitch+x*4;
                dst[0]=src[2];dst[1]=src[1];dst[2]=src[0];dst[3]=src[3];
            }
            result->UnlockRect(0);
        } else {result->Release();result=nullptr;}
    }
    if(image)reinterpret_cast<int(__cdecl*)(void*)>(0x802740)(image);
    g_cj.textures.push_back({source,result});return result;
}

void* __cdecl CjCollectMesh(void* atomic,void* weapon) {
    auto* geometry=*reinterpret_cast<CjGeometry**>(static_cast<uint8_t*>(atomic)+0x18);
    if(!geometry || !geometry->morph || !geometry->morph->vertices || !geometry->faces ||
       geometry->vertices<1 || geometry->vertices>100000 || geometry->triangles<1 || geometry->triangles>200000 ||
       geometry->materialCount<1 || geometry->materialCount>256)return atomic;
    CjMesh mesh{};mesh.atomic=atomic;mesh.geometry=geometry;
    void* skin=reinterpret_cast<void*(__cdecl*)(void*)>(0x7C7550)(geometry);
    if(skin && !weapon) {
        mesh.weights=reinterpret_cast<const float*(__cdecl*)(void*)>(0x7C77F0)(skin);
        mesh.indices=reinterpret_cast<const uint32_t*(__cdecl*)(void*)>(0x7C7800)(skin);
        mesh.bind=reinterpret_cast<const LeanMatrix*(__cdecl*)(void*)>(0x7C7810)(skin);
        mesh.bones=reinterpret_cast<int(__cdecl*)(void*)>(0x7C77E0)(skin);
    }
    mesh.positions.resize(geometry->vertices);g_cj.meshes.push_back(mesh);return atomic;
}

CVector CjTransform(const LeanMatrix& m,CVector p) {
    return Add(m.pos,Add(Mul(m.right,p.x),Add(Mul(m.forward,p.y),Mul(m.up,p.z))));
}

struct CjDrawVertex {float x,y,z,rhw;DWORD colour;float u,v;};

bool RenderCjTexture(IDirect3DDevice9* device) {
    if(!g_cj.clump || !g_cj.hierarchy)return false;
    if(g_cj.meshes.empty()) {
        CjForAtomics(g_cj.clump,&CjCollectMesh,nullptr);
        if(g_cj.weapon) {
            if(*static_cast<uint8_t*>(g_cj.weapon)==2)CjForAtomics(g_cj.weapon,&CjCollectMesh,reinterpret_cast<void*>(1));
            else CjCollectMesh(g_cj.weapon,reinterpret_cast<void*>(1));
        }
        if(g_cj.meshes.empty())return false;
        for(auto& mesh:g_cj.meshes)for(int i=0;i<mesh.geometry->materialCount;++i)
            CjTextureFor(mesh.geometry->materials[i]->texture,device);
        Log("preview: DirectX mesh renderer ready (%u meshes, %u textures)",static_cast<unsigned>(g_cj.meshes.size()),static_cast<unsigned>(g_cj.textures.size()));
    }
    if(!g_cj.image && FAILED(device->CreateTexture(768,512,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&g_cj.image,nullptr)))return false;
    if(!g_cj.depth && FAILED(device->CreateDepthStencilSurface(768,512,D3DFMT_D16,D3DMULTISAMPLE_NONE,0,TRUE,&g_cj.depth,nullptr)))return false;
    CVector min{1e6f,1e6f,1e6f},max{-1e6f,-1e6f,-1e6f};
    for(auto& mesh:g_cj.meshes) {
        const auto* g=mesh.geometry;
        const auto* frame=*reinterpret_cast<void**>(static_cast<uint8_t*>(mesh.atomic)+4);
        const auto* matrix=frame?reinterpret_cast<const LeanMatrix*(__cdecl*)(const void*)>(0x7F0990)(frame):nullptr;
        for(int i=0;i<g->vertices;++i) {
            const CVector local=g->morph->vertices[i];CVector p{};
            if(mesh.weights && mesh.indices && mesh.bind) {
                float total=0;
                for(int influence=0;influence<4;++influence) {
                    const float weight=mesh.weights[i*4+influence];
                    const unsigned bone=(mesh.indices[i]>>(influence*8))&255;
                    if(weight<=0 || bone>=static_cast<unsigned>(mesh.bones) || bone>=static_cast<unsigned>(g_cj.hierarchy->count))continue;
                    p=Add(p,Mul(CjTransform(g_cj.hierarchy->matrices[bone],CjTransform(mesh.bind[bone],local)),weight));total+=weight;
                }
                if(total<0.001f)p=local;
            } else p=matrix?CjTransform(*matrix,local):local;
            mesh.positions[i]=p;
            if(!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))return false;
            min.x=p.x<min.x?p.x:min.x;min.z=p.z<min.z?p.z:min.z;
            max.x=p.x>max.x?p.x:max.x;max.z=p.z>max.z?p.z:max.z;
        }
    }
    IDirect3DStateBlock9* state=nullptr;IDirect3DSurface9 *target=nullptr,*oldTarget=nullptr,*oldDepth=nullptr;
    if(FAILED(device->CreateStateBlock(D3DSBT_ALL,&state)))return false;
    if(FAILED(state->Capture())){state->Release();return false;}
    device->GetRenderTarget(0,&oldTarget);device->GetDepthStencilSurface(&oldDepth);g_cj.image->GetSurfaceLevel(0,&target);
    if(!oldTarget || !target){if(oldTarget)oldTarget->Release();if(oldDepth)oldDepth->Release();if(target)target->Release();state->Release();return false;}
    const HRESULT switched=device->SetRenderTarget(0,target);
    if(SUCCEEDED(switched)) {
        device->SetDepthStencilSurface(g_cj.depth);const D3DVIEWPORT9 viewport{0,0,768,512,0,1};device->SetViewport(&viewport);
        device->Clear(0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,D3DCOLOR_XRGB(18,28,35),1,0);
        device->SetVertexShader(nullptr);device->SetPixelShader(nullptr);device->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_TEX1);
        device->SetRenderState(D3DRS_LIGHTING,FALSE);device->SetRenderState(D3DRS_FOGENABLE,FALSE);device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
        device->SetRenderState(D3DRS_ZENABLE,TRUE);device->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);device->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);
        device->SetRenderState(D3DRS_STENCILENABLE,FALSE);device->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);device->SetRenderState(D3DRS_CLIPPLANEENABLE,0);
        device->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
        device->SetRenderState(D3DRS_ALPHATESTENABLE,TRUE);device->SetRenderState(D3DRS_ALPHAREF,10);device->SetRenderState(D3DRS_ALPHAFUNC,D3DCMP_GREATER);
        device->SetRenderState(D3DRS_COLORWRITEENABLE,0xF);
        device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);device->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
        device->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);device->SetTextureStageState(0,D3DTSS_ALPHAARG2,D3DTA_DIFFUSE);
        device->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);device->SetTextureStageState(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);
        device->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);device->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
        if(g_cj.framingHeight==0){g_cj.framingHeight=Clamp(max.z-min.z,1,3);g_cj.framingZ=(min.z+max.z)*0.5f;}
        const float cameraZ=g_cj.framingZ,distance=g_cj.framingHeight/(2*0.3666667f*0.83f);
        const float cameraX=g_cj.lean*g_cfg.leanCamera,yaw=g_menu.row>=7?0.45f:0;
        const float roll=g_cj.lean*g_cfg.leanRoll*0.01745329252f;
        const int wrist=reinterpret_cast<int(__cdecl*)(void*,int)>(0x7C51A0)(g_cj.hierarchy,24);
        if(wrist>=0 && wrist<g_cj.hierarchy->count) {
            const auto p=CjTransform(g_cj.hierarchy->matrices[wrist],g_cj.fireOffset);
            const auto view=PreviewViewPoint(p,yaw,cameraX,cameraZ,distance);
            if(view.z>0.1f)g_cj.muzzle={Clamp(0.5f+view.x/view.z/1.1f,0,1),Clamp(0.5f-view.y/view.z/0.7333334f,0,1)};
        }
        std::vector<CjDrawVertex> batch;
        for(auto& mesh:g_cj.meshes) {
            auto* g=mesh.geometry;
            for(int material=0;material<g->materialCount;++material) {
                batch.clear();const auto* m=g->materials[material];
                for(int face=0;face<g->triangles;++face) {
                    const auto& triangle=g->faces[face];if(triangle.material!=material)continue;
                    CjDrawVertex vertices[3];bool valid=true;
                    for(int j=0;j<3;++j) {
                        const int index=triangle.index[j];if(index>=g->vertices){valid=false;break;}
                        const auto p=PreviewViewPoint(mesh.positions[index],yaw,cameraX,cameraZ,distance);const float depth=p.z;
                        if(depth<0.1f){valid=false;break;}
                        const float x=p.x,y=p.y,rx=x*std::cos(roll)+y*std::sin(roll),ry=-x*std::sin(roll)+y*std::cos(roll);
                        vertices[j]={384+rx/depth/0.55f*384,256-ry/depth/0.3666667f*256,Clamp(1.002004f-0.1002004f/depth,0,1),1/depth,
                            D3DCOLOR_ARGB(m->colour.a,m->colour.r,m->colour.g,m->colour.b),g->uv[0]?g->uv[0][index*2]:0,g->uv[0]?g->uv[0][index*2+1]:0};
                    }
                    if(valid)batch.insert(batch.end(),vertices,vertices+3);
                }
                if(batch.empty())continue;
                auto* texture=CjTextureFor(m->texture,device);device->SetTexture(0,texture);
                device->SetTextureStageState(0,D3DTSS_COLOROP,texture?D3DTOP_MODULATE:D3DTOP_SELECTARG2);
                device->SetTextureStageState(0,D3DTSS_ALPHAOP,texture?D3DTOP_MODULATE:D3DTOP_SELECTARG2);
                device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,static_cast<UINT>(batch.size()/3),batch.data(),sizeof(CjDrawVertex));
            }
        }
    }
    device->SetRenderTarget(0,oldTarget);device->SetDepthStencilSurface(oldDepth);state->Apply();
    state->Release();target->Release();oldTarget->Release();if(oldDepth)oldDepth->Release();
    return SUCCEEDED(switched);
}
