@echo off
cd /d "%~dp0"
if not defined VSCMD_VER call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
cl /nologo /EHsc /O2 /wd4244 /wd4305 /D_CRT_SECURE_NO_WARNINGS /MT /std:c++17 /I"deps\include" AIT2409047.cpp /link /LIBPATH:"deps\lib" freeglut.lib opengl32.lib glu32.lib gdi32.lib
if errorlevel 1 exit /b 1
AIT2409047.exe

