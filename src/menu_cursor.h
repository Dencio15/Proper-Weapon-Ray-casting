#pragma once

IDirect3DTexture9* g_gtaCursor=nullptr;
HCURSOR g_uiPreviousCursor=nullptr;
bool g_uiCursorHidden=false;
int g_uiCursorHideCalls=0;

float MenuMouseDelta(float value,bool inverted) {return inverted?-value:value;}

bool LoadGtaCursor(IDirect3DDevice9* device) {
    if(g_gtaCursor)return true;
    FILE* file=nullptr;if(fopen_s(&file,"models\\fronten_pc.txd","rb") || !file)return false;
    fseek(file,0,SEEK_END);const long length=ftell(file);rewind(file);
    if(length<100 || length>2*1024*1024){fclose(file);return false;}
    std::vector<uint8_t> bytes(static_cast<size_t>(length));
    const bool read=fread(bytes.data(),1,bytes.size(),file)==bytes.size();fclose(file);if(!read)return false;
    const auto u32=[&](size_t offset){uint32_t value;memcpy(&value,bytes.data()+offset,4);return value;};
    for(size_t offset=0;offset+116<bytes.size();++offset) {
        if(u32(offset)!=0x15 || u32(offset+12)!=1)continue;
        const size_t header=offset+24;
        if(u32(header)!=9 || memcmp(bytes.data()+header+8,"mouse\0",6)!=0)continue;
        uint16_t width,height;memcpy(&width,bytes.data()+header+80,2);memcpy(&height,bytes.data()+header+82,2);
        const auto format=static_cast<D3DFORMAT>(u32(header+76));const size_t size=u32(header+88),start=header+92;
        if(!width || !height || width>256 || height>256 || start+size>bytes.size())return false;
        if(format!=D3DFMT_DXT1 && format!=D3DFMT_DXT3 && format!=D3DFMT_DXT5)return false;
        const size_t row=((width+3)/4)*(format==D3DFMT_DXT1?8:16),rows=(height+3)/4;
        if(size<row*rows)return false;
        IDirect3DTexture9* texture=nullptr;
        if(FAILED(device->CreateTexture(width,height,1,0,format,D3DPOOL_MANAGED,&texture,nullptr)))return false;
        D3DLOCKED_RECT locked{};
        if(FAILED(texture->LockRect(0,&locked,nullptr,0))){texture->Release();return false;}
        for(size_t y=0;y<rows;++y)memcpy(static_cast<uint8_t*>(locked.pBits)+y*locked.Pitch,bytes.data()+start+y*row,row);
        texture->UnlockRect(0);g_gtaCursor=texture;Log("menu: GTA cursor loaded from fronten_pc.txd");return true;
    }
    return false;
}

void UpdateGtaCursorVisibility() {
    if(g_menu.open) {
        if(!g_uiCursorHidden){
            g_uiPreviousCursor=GetCursor();g_uiCursorHidden=true;
            do {++g_uiCursorHideCalls;} while(ShowCursor(FALSE)>=0 && g_uiCursorHideCalls<16);
        }
        CURSORINFO info{};info.cbSize=sizeof info;
        if(GetCursorInfo(&info) && (info.flags&CURSOR_SHOWING)) {
            int attempts=0;
            do {++g_uiCursorHideCalls;++attempts;} while(ShowCursor(FALSE)>=0 && attempts<16);
        }
        SetCursor(nullptr);
    } else if(g_uiCursorHidden) {
        while(g_uiCursorHideCalls>0){ShowCursor(TRUE);--g_uiCursorHideCalls;}
        SetCursor(g_uiPreviousCursor);g_uiCursorHidden=false;
    }
}

void DrawGtaCursor(float scale) {
    auto& io=ImGui::GetIO();io.MouseDrawCursor=false;
    const ImVec2 p=io.MousePos;
    auto* draw=ImGui::GetForegroundDrawList();
    if(g_gtaCursor)draw->AddImage(reinterpret_cast<ImTextureID>(g_gtaCursor),p,{p.x+36*scale,p.y+36*scale});
    else {
        const ImVec2 points[]={{p.x,p.y},{p.x+5*scale,p.y+23*scale},{p.x+10*scale,p.y+16*scale},{p.x+20*scale,p.y+17*scale}};
        draw->AddConvexPolyFilled(points,4,IM_COL32(235,235,235,255));draw->AddPolyline(points,4,IM_COL32(18,18,18,255),ImDrawFlags_Closed,1.5f);
    }
}
