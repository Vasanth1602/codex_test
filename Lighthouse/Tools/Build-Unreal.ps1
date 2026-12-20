# Requires the Epic Windows installation and the Visual Studio C++ game development workload.
param([string]$UE = "C:\Program Files\Epic Games\UE_5.5", [switch]$Package)
$ErrorActionPreference = "Stop"
$Root = Split-Path $PSScriptRoot -Parent
$Project = Join-Path $Root "CipherCove.uproject"
$Build = Join-Path $UE "Engine\Build\BatchFiles\Build.bat"
$Editor = Join-Path $UE "Engine\Binaries\Win64\UnrealEditor.exe"
$Cook = Join-Path $UE "Engine\Build\BatchFiles\RunUAT.bat"
if (!(Test-Path $Build) -or !(Test-Path $Editor)) { throw "Unreal Engine 5.5 is missing. Specify -UE with the installation path." }
foreach ($Entry in Get-Content (Join-Path $PSScriptRoot 'assets.sha256')) {
    $Digest, $Relative = $Entry -split '  ',2
    $File = Join-Path $Root $Relative
    if ((Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash -ne $Digest) {
        throw "Asset verification failed for $Relative"
    }
}
& $Build CipherCoveEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE) { throw "Unreal Editor build failed." }
if (!$Package) {
    & $Editor $Project
    exit
}
$Material = Join-Path $Root "Content\Generated\M_Watch.uasset"
if (!(Test-Path $Material)) {
    $Init = Join-Path $Root "Content\Python\init_unreal.py"
    & (Join-Path $UE "Engine\Binaries\Win64\UnrealEditor-Cmd.exe") $Project -run=pythonscript "-script=$Init" -unattended -nop4
    if ($LASTEXITCODE -or !(Test-Path $Material)) { throw "Field material generation failed. Check the Unreal log." }
}
& $Cook BuildCookRun "-project=$Project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=$Root\build\Unreal"
if ($LASTEXITCODE) { throw "Windows packaging failed." }
