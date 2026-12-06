param(
    [string]$Destination
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$source = Join-Path $root "jni\lib\libembree3.a.gz"
if (-not $Destination) {
    $Destination = Join-Path $root "jni\lib\libembree3.a"
}

if (-not (Test-Path -LiteralPath $source)) {
    throw "Compressed library not found: $source"
}

$expectedSha256 = "42cc5745a2230754cecb9139cd099b06ab85bc56794801b53c8c1cc27bd9bddb"

if (Test-Path -LiteralPath $Destination) {
    $existingHash = (Get-FileHash -LiteralPath $Destination -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($existingHash -eq $expectedSha256) {
        Write-Host "libembree3.a is already restored."
        exit 0
    }
}

$destinationDirectory = Split-Path -Parent $Destination
New-Item -ItemType Directory -Path $destinationDirectory -Force | Out-Null
$temporaryPath = "$Destination.tmp"

try {
    $input = [IO.File]::OpenRead($source)
    $output = [IO.File]::Create($temporaryPath)
    $gzip = [IO.Compression.GZipStream]::new(
        $input,
        [IO.Compression.CompressionMode]::Decompress
    )
    $gzip.CopyTo($output)
    $gzip.Dispose()
    $output.Dispose()
    $input.Dispose()

    $actualHash = (Get-FileHash -LiteralPath $temporaryPath -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actualHash -ne $expectedSha256) {
        throw "SHA-256 mismatch: expected $expectedSha256, got $actualHash"
    }

    Move-Item -LiteralPath $temporaryPath -Destination $Destination -Force
    Write-Host "Restored and verified: $Destination"
}
finally {
    if (Test-Path -LiteralPath $temporaryPath) {
        Remove-Item -LiteralPath $temporaryPath -Force
    }
}
