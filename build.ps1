param([string]$Configuration = "Release")
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = $null
if (Test-Path $vswhere) {
    $found = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\MSBuild.exe" 2>$null | Select-Object -First 1
    if ($found -and (Test-Path $found)) { $msbuild = $found }
}
if (-not $msbuild) {
    $cmd = Get-Command msbuild.exe -ErrorAction SilentlyContinue
    if ($cmd) { $msbuild = $cmd.Source }
}
if (-not $msbuild) { throw "MSBuild not found" }
Write-Host "==> Building FormaExternal ($Configuration | x64)"
& $msbuild (Join-Path $root "FormaExternal.vcxproj") /p:Configuration=$Configuration /p:Platform=x64 /p:PlatformToolset=v145 /m /nologo /v:minimal
if ($LASTEXITCODE -ne 0) { throw "Build failed" }
$exe = Join-Path $root "build\bin\x64\$Configuration\FormaExternal.exe"
Write-Host "Build complete: $exe"
