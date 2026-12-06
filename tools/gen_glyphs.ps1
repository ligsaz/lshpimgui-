param(
    [string]$Root = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = "Stop"
$sources = @(
    (Join-Path $Root "jni\src\menu_aether.cpp"),
    (Join-Path $Root "jni\src\menu_pages.cpp")
)

$set = New-Object 'System.Collections.Generic.SortedSet[char]'
foreach ($file in $sources) {
    $text = [IO.File]::ReadAllText($file, [Text.Encoding]::UTF8)
    foreach ($ch in $text.ToCharArray()) {
        $code = [int]$ch
        if ($code -gt 0x7F -and -not ($code -ge 0xD800 -and $code -le 0xDFFF)) {
            [void]$set.Add($ch)
        }
    }
}

$sb = New-Object System.Text.StringBuilder
foreach ($ch in $set) {
    $s = [string]$ch
    if ($s -eq '"') { $s = '\"' }
    elseif ($s -eq '\') { $s = '\\' }
    [void]$sb.Append($s)
}
$glyphs = $sb.ToString()

$lines = New-Object System.Collections.Generic.List[string]
$lines.Add("#pragma once")
$lines.Add("// 由 tools/gen_glyphs.ps1 自动生成：菜单界面用到的全部非 ASCII 字符")
$lines.Add("// 重新生成：pwsh tools/gen_glyphs.ps1")
$lines.Add("static const char kMenuGlyphs[] =")

$chunk = 96
for ($i = 0; $i -lt $glyphs.Length; $i += $chunk) {
    $len = [Math]::Min($chunk, $glyphs.Length - $i)
    $piece = $glyphs.Substring($i, $len)
    $lines.Add('    "' + $piece + '"')
}
$lines.Add("    ;")
$lines.Add("")

$out = Join-Path $Root "jni\include\menu_glyphs.h"
[IO.File]::WriteAllText($out, ($lines -join "`r`n"), (New-Object Text.UTF8Encoding($false)))
Write-Host "glyph count: $($set.Count)"
Write-Host "written: $out"
