@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat"
cd /d E:\Proper-Weapon-Ray-casting-main
for %%T in (lean_math menu_state preview_math recoil_math spray) do (
 cl /nologo /EHsc /std:c++17 tests\%%T_test.cpp /Fe:tests\%%T_test.exe
 if errorlevel 1 exit /b 1
 tests\%%T_test.exe
 if errorlevel 1 exit /b 1
)
echo ALL_FIVE_TESTS_PASSED



