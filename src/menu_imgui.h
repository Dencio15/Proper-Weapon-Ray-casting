#pragma once

ImGuiContext* g_uiContext=nullptr;
IDirect3DDevice9* g_uiDevice=nullptr;
HWND g_uiWindow=nullptr;
WNDPROC g_uiWndProc=nullptr;
using UiResetFn=HRESULT(WINAPI*)(IDirect3DDevice9*,D3DPRESENT_PARAMETERS*);
UiResetFn g_uiReset=nullptr;
using UiEndSceneFn=HRESULT(WINAPI*)(IDirect3DDevice9*);
UiEndSceneFn g_uiEndScene=nullptr;
void RenderMenuFrame();
HRESULT WINAPI UiEndScene(IDirect3DDevice9* device) {
    if(device==g_uiDevice)RenderMenuFrame();
    return g_uiEndScene(device);
}
ImGuiStyle g_uiStyle;
ImVec2 g_uiMouse{600,400};

#include "menu_cursor.h"
#include "aim_debug.h"

void UiResetInput() {
    if(!g_uiContext)return;
    auto* previous=ImGui::GetCurrentContext();ImGui::SetCurrentContext(g_uiContext);
    auto& io=ImGui::GetIO();io.ClearEventsQueue();io.ClearInputKeys();io.ClearInputMouse();
    ImGui::SetCurrentContext(previous);
}

bool UiWantsTextInput() {
    if(!g_uiContext)return false;
    auto* previous=ImGui::GetCurrentContext();ImGui::SetCurrentContext(g_uiContext);
    const bool result=ImGui::GetIO().WantTextInput;ImGui::SetCurrentContext(previous);return result;
}

LRESULT CALLBACK UiWindowProc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
    if(message==WM_CLOSE && g_menu.open)CloseMenu();
    if(g_uiContext && g_menu.open) {
        if(message==WM_KEYDOWN && wp==VK_ESCAPE && !(lp&(1L<<30)))g_menu.escapePressed=true;
        SetCursor(nullptr);
        if(message==WM_SETCURSOR && LOWORD(lp)==HTCLIENT){SetCursor(nullptr);return TRUE;}
        auto* previous=ImGui::GetCurrentContext();ImGui::SetCurrentContext(g_uiContext);
        // Relative game input is the sole position source. Absolute Win32 moves
        // otherwise compete with it and flicker when button/key events are queued.
        const bool mouseMessage=(message>=WM_MOUSEFIRST && message<=WM_MOUSELAST) || message==WM_NCMOUSEMOVE || message==WM_MOUSELEAVE || message==WM_NCMOUSELEAVE;
        auto& io=ImGui::GetIO();
        int button=-1;bool down=false;
        if(message==WM_LBUTTONDOWN || message==WM_LBUTTONDBLCLK || message==WM_LBUTTONUP){button=0;down=message!=WM_LBUTTONUP;}
        if(message==WM_RBUTTONDOWN || message==WM_RBUTTONDBLCLK || message==WM_RBUTTONUP){button=1;down=message!=WM_RBUTTONUP;}
        if(message==WM_MBUTTONDOWN || message==WM_MBUTTONDBLCLK || message==WM_MBUTTONUP){button=2;down=message!=WM_MBUTTONUP;}
        if(message==WM_XBUTTONDOWN || message==WM_XBUTTONDBLCLK || message==WM_XBUTTONUP){button=GET_XBUTTON_WPARAM(wp)==XBUTTON1?3:4;down=message!=WM_XBUTTONUP;}
        if(button>=0)io.AddMouseButtonEvent(button,down);
        if(!mouseMessage || message==WM_MOUSEWHEEL || message==WM_MOUSEHWHEEL)
            ImGui_ImplWin32_WndProcHandler(window,message,wp,lp);
        ImGui::SetCurrentContext(previous);
        // The menu owns input; keep the game from reacting to sliders, typing or Escape.
        if(message==WM_SYSKEYDOWN && wp==VK_F4)return CallWindowProcA(g_uiWndProc,window,message,wp,lp);
        if((message>=WM_MOUSEFIRST && message<=WM_MOUSELAST) ||
           (message>=WM_KEYFIRST && message<=WM_KEYLAST))return 0;
    }
    if(g_menu.escape.consumed && wp==VK_ESCAPE && (message==WM_KEYDOWN || message==WM_KEYUP))return 0;
    return CallWindowProcA(g_uiWndProc,window,message,wp,lp);
}

HRESULT WINAPI UiReset(IDirect3DDevice9* device,D3DPRESENT_PARAMETERS* parameters) {
    auto* previous=ImGui::GetCurrentContext();
    if(g_uiContext) {ImGui::SetCurrentContext(g_uiContext);ImGui_ImplDX9_InvalidateDeviceObjects();}
    const HRESULT result=g_uiReset(device,parameters);
    if(g_uiContext && SUCCEEDED(result))ImGui_ImplDX9_CreateDeviceObjects();
    ImGui::SetCurrentContext(previous);return result;
}

bool InitUi() {
    if(g_uiContext)return true;
    auto* device=static_cast<IDirect3DDevice9*>(reinterpret_cast<void*(__cdecl*)()>(0x7F9D50)());
    if(!device)return false;
    D3DDEVICE_CREATION_PARAMETERS parameters{};
    if(FAILED(device->GetCreationParameters(&parameters)) || !parameters.hFocusWindow)return false;
    auto* previous=ImGui::GetCurrentContext();
    IMGUI_CHECKVERSION();g_uiContext=ImGui::CreateContext();
    ImGui::SetCurrentContext(g_uiContext);
    auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;
    io.ConfigFlags|=ImGuiConfigFlags_NoMouseCursorChange;
    char fontPath[MAX_PATH];GetWindowsDirectoryA(fontPath,MAX_PATH);
    strcat_s(fontPath,"\\Fonts\\segoeui.ttf");
    if(GetFileAttributesA(fontPath)!=INVALID_FILE_ATTRIBUTES)io.Fonts->AddFontFromFileTTF(fontPath,20);
    if(io.Fonts->Fonts.empty())io.Fonts->AddFontDefault();
    ImGui::StyleColorsDark();auto& style=ImGui::GetStyle();
    style.WindowPadding={22,18};style.FramePadding={9,7};style.ItemSpacing={12,10};
    style.WindowRounding=8;style.ChildRounding=6;style.FrameRounding=4;style.GrabRounding=3;
    style.WindowBorderSize=1;style.ChildBorderSize=1;style.ScrollbarSize=10;
    style.Colors[ImGuiCol_WindowBg]={0.055f,0.075f,0.09f,0.99f};
    style.Colors[ImGuiCol_ChildBg]={0.075f,0.10f,0.12f,1};
    style.Colors[ImGuiCol_TitleBg]=style.Colors[ImGuiCol_TitleBgActive]={0.085f,0.11f,0.13f,1};
    style.Colors[ImGuiCol_Border]={0.2f,0.25f,0.28f,0.6f};
    style.Colors[ImGuiCol_FrameBg]={0.12f,0.16f,0.19f,1};
    style.Colors[ImGuiCol_FrameBgHovered]={0.19f,0.24f,0.27f,1};
    style.Colors[ImGuiCol_FrameBgActive]={0.24f,0.29f,0.32f,1};
    style.Colors[ImGuiCol_Button]={0.15f,0.20f,0.23f,1};
    style.Colors[ImGuiCol_ButtonHovered]={0.26f,0.32f,0.35f,1};
    style.Colors[ImGuiCol_ButtonActive]={0.34f,0.39f,0.40f,1};
    style.Colors[ImGuiCol_Header]={0.20f,0.26f,0.29f,1};
    style.Colors[ImGuiCol_HeaderHovered]={0.25f,0.31f,0.34f,1};
    style.Colors[ImGuiCol_HeaderActive]={0.30f,0.36f,0.38f,1};
    style.Colors[ImGuiCol_SliderGrab]=style.Colors[ImGuiCol_CheckMark]={0.89f,0.70f,0.36f,1};
    style.Colors[ImGuiCol_SliderGrabActive]={1,0.81f,0.47f,1};
    g_uiStyle=style;
    if(!ImGui_ImplWin32_Init(parameters.hFocusWindow) || !ImGui_ImplDX9_Init(device)) {
        if(io.BackendPlatformUserData)ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext(g_uiContext);g_uiContext=nullptr;ImGui::SetCurrentContext(previous);return false;
    }
    auto** table=*reinterpret_cast<void***>(device);DWORD protect=0;
    if(!VirtualProtect(&table[16],27*sizeof(void*),PAGE_EXECUTE_READWRITE,&protect)) {
        ImGui_ImplDX9_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext(g_uiContext);
        g_uiContext=nullptr;ImGui::SetCurrentContext(previous);return false;
    }
    g_uiReset=reinterpret_cast<UiResetFn>(table[16]);
    g_uiEndScene=reinterpret_cast<UiEndSceneFn>(table[42]);
    InterlockedExchangePointer(&table[16],reinterpret_cast<void*>(&UiReset));
    InterlockedExchangePointer(&table[42],reinterpret_cast<void*>(&UiEndScene));
    DWORD ignored;VirtualProtect(&table[16],27*sizeof(void*),protect,&ignored);
    g_uiDevice=device;g_uiWindow=parameters.hFocusWindow;
    SetLastError(0);
    g_uiWndProc=reinterpret_cast<WNDPROC>(SetWindowLongPtrA(g_uiWindow,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(&UiWindowProc)));
    if(!g_uiWndProc) {
        Log("menu: cannot subclass game window (error %lu)",GetLastError());
        VirtualProtect(&table[16],27*sizeof(void*),PAGE_EXECUTE_READWRITE,&protect);
        InterlockedExchangePointer(&table[16],reinterpret_cast<void*>(g_uiReset));
        InterlockedExchangePointer(&table[42],reinterpret_cast<void*>(g_uiEndScene));
        VirtualProtect(&table[16],27*sizeof(void*),protect,&ignored);
        ImGui_ImplDX9_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext(g_uiContext);
        g_uiContext=nullptr;ImGui::SetCurrentContext(previous);return false;
    }
    RECT client{};GetClientRect(g_uiWindow,&client);g_uiMouse={client.right*0.5f,client.bottom*0.5f};
    Log("menu: Dear ImGui 1.91.9b / DirectX 9 ready");ImGui::SetCurrentContext(previous);return true;
}

bool DrawMenuControl(MenuItem& item) {
    switch(item.kind) {
    case MenuKind::Toggle:return ImGui::Checkbox("##value",static_cast<bool*>(item.value));
    case MenuKind::Origin: {
        int value=*static_cast<bool*>(item.value)?0:1;
        if(ImGui::Combo("##value",&value,"Muzzle\0Origin\0")){*static_cast<bool*>(item.value)=value==0;return true;}return false;
    }
    case MenuKind::Key: {
        char value[64];MenuValue(item,value,sizeof value);
        if(ImGui::Button(g_menu.capture && g_menuItems[g_menu.row].value==item.value?"Press key...":value,{-1,0}))g_menu.capture=true;
        return false;
    }
    case MenuKind::Float:
    case MenuKind::Milliseconds: {
        const bool ms=item.kind==MenuKind::Milliseconds;
        float value=*static_cast<float*>(item.value)*(ms?1000:1);
        float min=item.min,max=item.max;
        if(item.value==&g_cfg.minPx)max=g_cfg.maxPx;
        if(item.value==&g_cfg.maxPx)min=g_cfg.minPx;
        if(ImGui::SliderFloat("##value",&value,min*(ms?1000:1),max*(ms?1000:1),ms?"%.0f":"%.3g",ImGuiSliderFlags_AlwaysClamp)) {
            *static_cast<float*>(item.value)=value/(ms?1000:1);return true;
        }return false;
    }
    case MenuKind::Int: {
        int value=static_cast<int>(*static_cast<unsigned*>(item.value));
        if(ImGui::SliderInt("##value",&value,static_cast<int>(item.min),static_cast<int>(item.max))) {
            *static_cast<unsigned*>(item.value)=static_cast<unsigned>(value);return true;
        }return false;
    }
    case MenuKind::Byte:
    case MenuKind::Colour: {
        int value=*static_cast<uint8_t*>(item.value);
        if(ImGui::SliderInt("##value",&value,0,255)){*static_cast<uint8_t*>(item.value)=static_cast<uint8_t>(value);return true;}return false;
    }
    }
    return false;
}

void DrawImGuiMenu(float scale) {
    const auto& io=ImGui::GetIO();
    ImGui::SetNextWindowSize({660*scale,600*scale},ImGuiCond_Always);
    ImGui::SetNextWindowPos({io.DisplaySize.x*0.5f,io.DisplaySize.y*0.5f},ImGuiCond_Always,{0.5f,0.5f});
    bool visible=true,close=false;
    if(ImGui::Begin("Proper Aim",&visible,ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings)) {
        const char* groups[]={"Leaning","Aiming","Marker","Tracers","Recoil"};
        for(int group=0;group<kMenuGroupCount;++group) {
            if(group)ImGui::SameLine();
            const bool selected=MenuGroup(g_menu.row)==group;
            if(selected)ImGui::PushStyleColor(ImGuiCol_Button,{0.39f,0.30f,0.16f,1});
            if(ImGui::Button(groups[group],{106*scale,32*scale})){g_menu.row=kMenuGroupStarts[group];g_menu.capture=false;}
            if(selected)ImGui::PopStyleColor();
        }
        ImGui::Spacing();
        ImGui::BeginChild("settings",{0,-105*scale},ImGuiChildFlags_Borders);
        const int group=MenuGroup(g_menu.row);
        if(ImGui::BeginTable("values",2,ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Setting",ImGuiTableColumnFlags_WidthStretch,1.2f);
            ImGui::TableSetupColumn("Value",ImGuiTableColumnFlags_WidthStretch,1);
            for(int row=kMenuGroupStarts[group];row<kMenuGroupStarts[group+1];++row) {
                auto& item=g_menuItems[row];ImGui::PushID(row);ImGui::TableNextRow(0,39*scale);ImGui::TableNextColumn();
                if(ImGui::Selectable(item.label,row==g_menu.row,0,{0,30*scale})){g_menu.row=row;g_menu.capture=false;}
                ImGui::TableNextColumn();ImGui::SetNextItemWidth(-1);
                const bool changed=DrawMenuControl(item);
                if(changed || ImGui::IsItemActivated()){g_menu.row=row;item.dirty|=changed;}
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        if(group==1) {
            ImGui::Separator();ImGui::Checkbox("Obstruction debug",&g_cfg.debug);
            bool spreadChanged=ImGui::Combo("Spread mode",&g_cfg.spreadMode,"Original\0Distributed\0Zero spread\0");
            spreadChanged|=ImGui::SliderFloat("Spread scale",&g_cfg.spreadScale,0,2,"%.2f");
            if(spreadChanged){char v[32];snprintf(v,sizeof v,"%d",g_cfg.spreadMode);WritePrivateProfileStringA("Spread","Mode",v,".\\aimfix.ini");snprintf(v,sizeof v,"%.3f",g_cfg.spreadScale);WritePrivateProfileStringA("Spread","Scale",v,".\\aimfix.ini");}

            ImGui::TextDisabled("Shows shot lines and impact points while aiming.");
            static int calibratedWeapon=24;
            ImGui::Separator();
            ImGui::SliderInt("Weapon ID",&calibratedWeapon,22,34);
            auto& calibration=g_weaponCalibration[calibratedWeapon];
            float values[]={calibration.muzzle.x,calibration.muzzle.y,calibration.muzzle.z};
            bool changed=ImGui::SliderFloat3("Muzzle offset (m)",values,-0.5f,0.5f,"%.3f");
            if(ImGui::Button("Reset muzzle offset")){values[0]=values[1]=values[2]=0;changed=true;}
            if(changed) {
                calibration.muzzle={values[0],values[1],values[2]};
                char section[32],value[32];snprintf(section,sizeof section,"Weapon%d",calibratedWeapon);
                const char* keys[]={"MuzzleX","MuzzleY","MuzzleZ"};
                for(int axis=0;axis<3;++axis) {
                    snprintf(value,sizeof value,"%.4f",values[axis]);
                    if(!WritePrivateProfileStringA(section,keys[axis],value,".\\aimfix.ini"))g_menu.saveFailed=true;
                }
            }
            ImGui::TextWrapped("Weapon-local muzzle calibration. Does not move the visible weapon or remove bullet spread. Zero preserves the original muzzle.");

        }
        if(group==4) {
            if(ImGui::Checkbox("Repeatable spray pattern",&g_cfg.patternRecoil)) {
                ResetRecoil();
                WritePrivateProfileStringA("Recoil","Pattern",g_cfg.patternRecoil?"1":"0",".\\aimfix.ini");
            }
            ImGui::TextWrapped("Pattern climbs then sways. Counter with your mouse. Recovery starts 300 ms after the last shot; direction mode below applies only with patterns off.");

            if(ImGui::Combo("Recoil directions",&g_cfg.recoilMode,"Up and sideways\0Up only\0All directions\0")){char v[16];snprintf(v,sizeof v,"%d",g_cfg.recoilMode);WritePrivateProfileStringA("Recoil","Mode",v,".\\aimfix.ini");}

            ImGui::Separator();
            ImGui::TextWrapped("Weapon-specific upward kick with smooth recovery. Crouching reduces kick. UltimateFP handles first-person recoil.");
        }
        ImGui::EndChild();
        if(g_menu.capture)ImGui::TextUnformatted("Press a key or mouse button. Escape cancels.");
        else if(g_menu.saveFailed)ImGui::TextColored({1,0.55f,0.45f,1},"Save failed. Close to retry.");
        else if(g_menu.resetNotice)ImGui::TextDisabled("Default settings restored.");
        else ImGui::TextDisabled("Changes apply immediately. F9 or Escape saves and closes.");
        ImGui::Spacing();
        if(ImGui::Button("Reset defaults",{160*scale,34*scale}))ResetMenuSettings();
        ImGui::SameLine();
        if(ImGui::Button("Save & close",{-1,34*scale}))close=true;
    }
    ImGui::End();if(!visible || close)CloseMenu();
}

void DrawMenu() { InitUi(); UpdateGtaCursorVisibility(); }

void RenderMenuFrame() {
    if(!g_uiContext || (!g_menu.open && !g_cfg.debug))return;
    if(g_uiDevice->TestCooperativeLevel()!=D3D_OK)return;
    static uint32_t lastFrame=UINT32_MAX;
    const uint32_t frame=*reinterpret_cast<const uint32_t*>(0xB7CB4C);
    if(frame==lastFrame)return;lastFrame=frame;
    auto* previous=ImGui::GetCurrentContext();ImGui::SetCurrentContext(g_uiContext);
    ImGui_ImplDX9_NewFrame();
    auto& io=ImGui::GetIO();
    // Keep the standard Win32 backend for keys/characters, without its OS-position polling.
    RECT client{};GetClientRect(g_uiWindow,&client);io.DisplaySize={static_cast<float>(client.right),static_cast<float>(client.bottom)};
    static LARGE_INTEGER last{};LARGE_INTEGER now{},frequency{};QueryPerformanceCounter(&now);QueryPerformanceFrequency(&frequency);
    io.DeltaTime=last.QuadPart?Clamp(static_cast<float>(now.QuadPart-last.QuadPart)/static_cast<float>(frequency.QuadPart),0.001f,0.1f):1.0f/60;
    last=now;
    io.AddKeyEvent(ImGuiMod_Ctrl,(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0);
    io.AddKeyEvent(ImGuiMod_Shift,(GetAsyncKeyState(VK_SHIFT)&0x8000)!=0);
    io.AddKeyEvent(ImGuiMod_Alt,(GetAsyncKeyState(VK_MENU)&0x8000)!=0);
    float scale=Clamp(io.DisplaySize.x/1100,0.6f,1.15f);
    if(600*scale>io.DisplaySize.y-40)scale=(io.DisplaySize.y-40)/600;
    if(scale<=0){ImGui::SetCurrentContext(previous);return;}
    ImGui::GetStyle()=g_uiStyle;ImGui::GetStyle().ScaleAllSizes(scale);io.FontGlobalScale=scale;
    if(g_menu.open) {
        // This virtual cursor is the only mouse-position source for ImGui.
        const float dx=*reinterpret_cast<const float*>(0xB73424),dy=*reinterpret_cast<const float*>(0xB73428);
        if(std::isfinite(dx) && std::isfinite(dy)) {
            g_uiMouse.x=Clamp(g_uiMouse.x+Clamp(MenuMouseDelta(dx,*reinterpret_cast<const bool*>(0xBA6744)),-200,200),0,io.DisplaySize.x-1);
            g_uiMouse.y=Clamp(g_uiMouse.y+Clamp(MenuMouseDelta(dy,*reinterpret_cast<const bool*>(0xBA6745)),-200,200),0,io.DisplaySize.y-1);
        }
        io.AddMousePosEvent(g_uiMouse.x,g_uiMouse.y);SetCursor(nullptr);LoadGtaCursor(g_uiDevice);
        const int keys[]={VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_XBUTTON1,VK_XBUTTON2};
        for(int button=0;button<5;++button)io.AddMouseButtonEvent(button,(GetAsyncKeyState(keys[button])&0x8000)!=0);
    }
    io.MouseDrawCursor=false;
    ImGui::NewFrame();
    if(g_menu.open){DrawImGuiMenu(scale);DrawGtaCursor(scale);}
    DrawObstructionDebug();ImGui::Render();
    ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
    static bool logged=false;
    if(!logged && ImGui::GetDrawData()->TotalVtxCount>0) {Log("menu: EndScene overlay rendered (%d vertices)",ImGui::GetDrawData()->TotalVtxCount);logged=true;}
    ImGui::SetCurrentContext(previous);
}
