@echo off

IF NOT EXIST ..\build mkdir ..\build
pushd ..\build

REM to write into the file assetLoad = 1
REM to package the build for playing package = 1
REM to load the game from the .asset file loadFromFile = 1

set /a assetLoad=0
set /a package=0
set /a loadFromFile=0


if %assetLoad% EQU 1 (
   IF NOT EXIST ..\package mkdir ..\package
)

if %package% EQU 1 (
   IF NOT EXIST ..\package\build mkdir ..\package\build
   pushd ..\package\build
)

set commonCompilerFlags=-nologo -Gm- -GR- -EHa- -Oi -WX -W4 -wd4201 -wd4100 -wd4101 -wd4189 -wd4505 -wd4324 -DTEST_INTERNAL=1 -DTEST_SLOW=1 -DTEST_WIN32=1 -DUSE_FORTY_MATH_FAST=1 -DASSET_LOAD=%assetLoad% -DLOAD_FROM_FILE=%loadFromFile% -DPACKAGE=%package% -FC -Zi

set commonLinkerFlags=-incremental:no user32.lib gdi32.lib winmm.lib d3d11.lib dxgi.lib D3DCompiler.lib /LIBPATH:"D:\ExternalCustomAPIs\MemoryPools\dll" memory_pools.lib

fxc.exe -nologo /Od /Zi /T vs_5_0 /Fo vs.cso "S:\code\vs.hlsl"
fxc.exe -nologo /Od /Zi /T ps_5_0 /Fo ps.cso "S:\code\ps.hlsl"

fxc.exe -nologo /Od /Zi /T vs_5_0 /Fo ocean_vs.cso "S:\code\ocean_vs.hlsl"
fxc.exe -nologo /Od /Zi /T ps_5_0 /Fo ocean_ps.cso "S:\code\ocean_ps.hlsl"

fxc.exe -nologo /Od /Zi /T vs_5_0 /E VS /Fo ui_vs.cso "S:\code\ui_shader_ps.hlsl"
fxc.exe -nologo /Od /Zi /T ps_5_0 /E PS /Fo ui_ps.cso "S:\code\ui_shader_ps.hlsl"

fxc.exe -nologo /Od /Zi /T vs_5_0 /E VS /Fo pp_vs.cso "S:\code\post_process_vs.hlsl"
fxc.exe -nologo /Od /Zi /T ps_5_0 /E PS /Fo pp_ps.cso "S:\code\post_process_ps.hlsl"

fxc.exe -nologo /Od /Zi /T ps_5_0 /E PS /Fo line_shader_ps.cso "S:\code\line_shader_ps.hlsl"

fxc.exe -nologo /Od /Zi /T vs_5_0 /Fo terrain_vs.cso "S:\code\terrain_vs.hlsl"

if %package% EQU 1 (
   cl %commonCompilerFlags% ..\..\code\sail_game_layer.cpp /LD /link /EXPORT:SailUpdate /EXPORT:SailInitialize
   rc.exe -nologo ..\..\code\app.rc 
   cl %commonCompilerFlags% ..\..\code\sail_win32.cpp ..\..\code\app.res /link %commonLinkerFlags%   
) else (
  cl %commonCompilerFlags% ..\code\sail_game_layer.cpp /LD /link /EXPORT:SailUpdate /EXPORT:SailInitialize
REM  rc.exe  ..\code\app.rc 
  cl %commonCompilerFlags% ..\code\sail_win32.cpp  /link %commonLinkerFlags%
)


popd
