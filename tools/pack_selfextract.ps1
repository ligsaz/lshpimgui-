param(
    [Parameter(Mandatory = $true)][string]$Elf,
    [Parameter(Mandatory = $true)][string]$Out
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$source = Join-Path $root "1aLS快捷编译工具.sh"
if (-not (Test-Path $source)) { throw "缺少自解压模板: $source" }

$text = [IO.File]::ReadAllText($source, [Text.Encoding]::UTF8)
$match = [regex]::Match($text, 'echo "(?<b64>[A-Za-z0-9+/=\s]+)" \| base64 -d > \$you_shell')
if (-not $match.Success) { throw "未在模板中找到 base64 自解压头" }

$b64 = ($match.Groups['b64'].Value -replace '\s', '')
$header = [Convert]::FromBase64String($b64)
$headerText = [Text.Encoding]::UTF8.GetString($header)
$lineCount = ($headerText -split "`n").Count
if ($lineCount -ne 44) { throw "自解压头行数异常: $lineCount（应为 44）" }

$memory = New-Object IO.MemoryStream
$gzip = New-Object IO.Compression.GZipStream($memory, [IO.Compression.CompressionLevel]::Optimal, $true)
$input = [IO.File]::OpenRead((Resolve-Path $Elf))
$input.CopyTo($gzip)
$input.Close()
$gzip.Close()
$payload = $memory.ToArray()
$memory.Close()

$outDir = Split-Path -Parent $Out
if ($outDir) { New-Item -ItemType Directory -Force $outDir | Out-Null }
$stream = [IO.File]::Create($Out)
$stream.Write($header, 0, $header.Length)
$stream.Write($payload, 0, $payload.Length)
$stream.Close()

# 回读验证：解压尾部必须与原始 ELF 完全一致
$all = [IO.File]::ReadAllBytes($Out)
$tail = New-Object byte[] ($all.Length - $header.Length)
[Array]::Copy($all, $header.Length, $tail, 0, $tail.Length)
$verifyStream = New-Object IO.MemoryStream(, $tail)
$verifyGzip = New-Object IO.Compression.GZipStream($verifyStream, [IO.Compression.CompressionMode]::Decompress)
$verifyOut = New-Object IO.MemoryStream
$verifyGzip.CopyTo($verifyOut)
$verifyGzip.Close()
$verifyBytes = $verifyOut.ToArray()
$original = [IO.File]::ReadAllBytes((Resolve-Path $Elf))
if ($verifyBytes.Length -ne $original.Length) { throw "自解压校验失败：长度不一致" }
for ($i = 0; $i -lt $original.Length; $i++) {
    if ($verifyBytes[$i] -ne $original[$i]) { throw "自解压校验失败：偏移 $i 不一致" }
}

Write-Host ("self-extract ok: header={0} payload={1} total={2}" -f $header.Length,
    $payload.Length, (Get-Item $Out).Length)
