$ErrorActionPreference = "Stop"
$here = $PSScriptRoot
$root = Resolve-Path "$here\..\.."
$vs = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat"
if (-not (Test-Path $vs)) { throw "Visual Studio 18 Community not found" }

$out = Join-Path $here "out"
New-Item -ItemType Directory -Force $out | Out-Null

$sources = @(
    (Join-Path $here "preview.cpp"),
    (Join-Path $here "preview_globals.cpp"),
    (Join-Path $here "stb_impl.cpp"),
    (Join-Path $here "imgui_impl_dx11.cpp"),
    (Join-Path $root "jni\src\ImGui\imgui.cpp"),
    (Join-Path $root "jni\src\ImGui\imgui_draw.cpp"),
    (Join-Path $root "jni\src\ImGui\imgui_tables.cpp"),
    (Join-Path $root "jni\src\ImGui\imgui_widgets.cpp"),
    (Join-Path $root "jni\src\menu_fx.cpp")
) | ForEach-Object { '"' + $_ + '"' }

$includes = @(
    (Join-Path $here "stub"),
    $here,
    (Join-Path $root "jni\src"),
    (Join-Path $root "jni\include"),
    (Join-Path $root "jni\include\ImGui"),
    (Join-Path $root "jni\include\My_Utils")
) | ForEach-Object { "/I`"$_`"" }

$cmd = "`"$vs`" -arch=x64 && cd /d `"$here`" && cl /nologo /std:c++17 /EHsc /O2 /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /DMENU_PREVIEW " +
    ($includes -join " ") + " " + ($sources -join " ") + " /link /OUT:preview.exe"
cmd.exe /d /s /c $cmd
if ($LASTEXITCODE -ne 0) { throw "Preview compilation failed" }

Push-Location $here
& (Join-Path $here "preview.exe") "out/menu"
Pop-Location
