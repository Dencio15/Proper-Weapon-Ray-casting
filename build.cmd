@echo off
setlocal
cl /nologo /LD /O2 /MT /W4 /EHsc /std:c++17 /Ithird_party\imgui src\aimfix.cpp third_party\imgui\imgui.cpp third_party\imgui\imgui_draw.cpp third_party\imgui\imgui_tables.cpp third_party\imgui\imgui_widgets.cpp third_party\imgui\backends\imgui_impl_dx9.cpp third_party\imgui\backends\imgui_impl_win32.cpp /Fe:files\aimfix.asi /link /DLL d3d9.lib user32.lib
exit /b %errorlevel%
