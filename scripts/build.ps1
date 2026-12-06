# ROCLIC
param(
    [ValidateSet('windows-msvc', 'windows-mingw')]
    [string]$Preset = 'windows-msvc',
    [int]$Jobs = 4
)
$ErrorActionPreference = 'Stop'
if (-not $env:VCPKG_ROOT) { throw 'Set VCPKG_ROOT to a bootstrapped vcpkg checkout.' }
foreach ($toolName in @('cmake', 'ctest', 'git', 'python')) {
    if (-not (Get-Command $toolName -ErrorAction SilentlyContinue)) { throw "Missing tool: $toolName" }
}
# ROCLIC
$projectRoot = Split-Path $PSScriptRoot -Parent
Push-Location -LiteralPath $projectRoot
try {
    & cmake --preset $Preset
    if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed.' }
    & cmake --build --preset $Preset --parallel $Jobs
    if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
    & ctest --preset $Preset
    if ($LASTEXITCODE -ne 0) { throw 'Tests failed.' }
} finally { Pop-Location }
# ROCLIC
