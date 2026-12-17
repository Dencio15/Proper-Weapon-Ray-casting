#include "../src/aimfix.cpp"
#include <cassert>
#include <limits>
#include <string>
#include "../third_party/imgui/imgui_internal.h"

int main() {
    assert(MenuMouseDelta(12,false)==12 && MenuMouseDelta(12,true)==-12);
    assert(MenuMouseDelta(-8,true)==8);
    IMGUI_CHECKVERSION();
    auto* context=ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1280,800};io.DeltaTime=1.0f/60;
    io.Fonts->AddFontDefault();io.Fonts->Build();
    g_menu.open=true;
    g_uiContext=context;
    UiWindowProc(nullptr,WM_KEYDOWN,VK_ESCAPE,0);
    UiWindowProc(nullptr,WM_KEYUP,VK_ESCAPE,0);
    assert(g_menu.escapePressed); // a complete tap between game frames is retained
    g_menu.escapePressed=false;g_uiContext=nullptr;
    std::vector<std::string> defaults;
    for(const auto& item:g_menuItems){char value[64];MenuValue(item,value,sizeof value,true);defaults.emplace_back(value);}
    g_cfg.leanBody=29;g_cfg.tracer=false;g_cfg.fromMuzzle=false;g_cfg.debug=true;
    ResetMenuSettings();
    assert(!g_cfg.debug && g_cfg.fromMuzzle && g_menu.resetNotice);
    for(int row=0;row<kMenuCount;++row){char value[64];MenuValue(g_menuItems[row],value,sizeof value,true);assert(defaults[row]==value && g_menuItems[row].dirty);}
    for(int row=0;row<kMenuCount;++row) {
        g_menu.row=row;
        ImGui::NewFrame();DrawImGuiMenu(0.8f);ImGui::Render();
        auto* window=ImGui::FindWindowByName("Proper Aim");
        assert(window && (window->Flags&ImGuiWindowFlags_NoMove));
        assert(window->Size.x<=660 && ImGui::FindWindowByName("Proper Aim/preview")==nullptr);
        assert(std::fabs(window->Pos.x-(io.DisplaySize.x-window->Size.x)*0.5f)<1.1f);
        const auto* data=ImGui::GetDrawData();
        assert(data && data->Valid && data->TotalVtxCount>0);
        for(int list=0;list<data->CmdListsCount;++list) {
            for(const auto& vertex:data->CmdLists[list]->VtxBuffer)
                assert(std::isfinite(vertex.pos.x) && std::isfinite(vertex.pos.y));
        }
    }
    // Exercise the same save path used by closing the in-game menu, isolated from user settings.
    char previous[MAX_PATH],temp[MAX_PATH],directory[MAX_PATH];
    assert(GetCurrentDirectoryA(MAX_PATH,previous));assert(GetTempPathA(MAX_PATH,temp));
    assert(GetTempFileNameA(temp,"pwr",0,directory));assert(DeleteFileA(directory));assert(CreateDirectoryA(directory,nullptr));
    assert(SetCurrentDirectoryA(directory));
    for(auto& item:g_menuItems)item.dirty=true;
    g_cfg.debug=true;SaveMenuSettings();assert(!g_menu.saveFailed);
    assert(GetPrivateProfileIntA("Debug","Enabled",0,".\\aimfix.ini")==1);
    for(const auto& item:g_menuItems) {
        char expected[64],actual[64];MenuValue(item,expected,sizeof expected,true);
        GetPrivateProfileStringA(item.section,item.key,"missing",actual,sizeof actual,".\\aimfix.ini");
        assert(strcmp(actual,expected)==0 && !item.dirty);
    }
    assert(DeleteFileA("aimfix.ini"));assert(SetCurrentDirectoryA(previous));assert(RemoveDirectoryA(directory));
    ImGui::DestroyContext(context);
    puts("PASS: compact options menu, Escape tap, defaults reset and 31 stored settings.");
}
