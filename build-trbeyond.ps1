param([switch]$Debug,[switch]$BuildOnly,[switch]$RunTests,[string]$Compiler)
$ErrorActionPreference = 'Stop'
if ($RunTests -and -not (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'tests/frontend_test.h'))) {
    throw '-RunTests requires the local development test files. Omit it to build the game.'
}
. (Join-Path $PSScriptRoot 'tools/build-version.ps1')
New-Item -ItemType Directory -Path (Join-Path $PSScriptRoot 'build') -Force | Out-Null
$versionResource = Join-Path $PSScriptRoot 'build/game-version.rc'
@"
#include <windows.h>
1 VERSIONINFO
FILEVERSION $resourceVersion
PRODUCTVERSION $resourceVersion
FILEFLAGSMASK 0x3fL
FILEFLAGS 0
FILEOS 0x40004L
FILETYPE 1
BEGIN
 BLOCK "StringFileInfo"
 BEGIN
  BLOCK "040904B0"
  BEGIN
   VALUE "FileDescription", "Tomb Raider Beyond\0"
   VALUE "ProductName", "Tomb Raider Beyond\0"
   VALUE "FileVersion", "$fileVersion\0"
   VALUE "ProductVersion", "$releaseVersion\0"
   VALUE "OriginalFilename", "TombRaiderBeyond.exe\0"
  END
 END
 BLOCK "VarFileInfo"
 BEGIN
  VALUE "Translation", 0x409, 1200
 END
END
"@ | Set-Content -LiteralPath $versionResource -Encoding ascii
$env:ZIG_GLOBAL_CACHE_DIR = Join-Path $PSScriptRoot 'work\zig-global-cache'
$env:ZIG_LOCAL_CACHE_DIR = Join-Path $PSScriptRoot 'work\zig-local-cache'
. (Join-Path $PSScriptRoot 'tools/build-sources.ps1')
$Compiler = Resolve-BeyondCompiler $Compiler
$testDefines = @()
if ($RunTests) { $testDefines += '-DTOMB_BUILD_TESTS' }
$optimization = if ($Debug) { '-O0' } else { '-O2' }
$outputName = if ($Debug) { 'tomb_preview_debug.exe' } else { 'tomb_preview.exe' }
$targets = Get-BeyondBuildSources
$sources = $targets.Application
& $compiler cc -target x86_64-windows-gnu -std=c11 $optimization -g -Wall -Wextra -Werror -pedantic @sources (Join-Path $PSScriptRoot 'third_party/cJSON/cJSON.c') -lws2_32 -lwinhttp -lwindowscodecs -lole32 @testDefines $versionResource -I (Join-Path $PSScriptRoot 'third_party/SDL3/include') (Join-Path $PSScriptRoot 'third_party/SDL3/lib/SDL3.lib') -lopengl32 -lgdi32 -luser32 -lwinmm -ldsound -lavrt '-Wl,--subsystem,windows' -o (Join-Path $PSScriptRoot "build\$outputName")
if ($LASTEXITCODE -ne 0) { throw "Preview compilation failed: $LASTEXITCODE" }
Write-Output "Built $outputName"
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'third_party/SDL3/bin/SDL3.dll') -Destination (Join-Path $PSScriptRoot 'build/SDL3.dll') -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'third_party/openxr/bin/openxr_loader.dll') -Destination (Join-Path $PSScriptRoot 'build/openxr_loader.dll') -Force
& $compiler cc -target x86-windows-gnu -std=c11 $optimization -Wall -Wextra -Werror $targets.StartupPlayer -o (Join-Path $PSScriptRoot 'build/tr4-startup-player.exe') -luser32 -lgdi32 -ldsound -ldxguid
if($LASTEXITCODE -ne 0){throw 'TR4 startup decoder adapter compilation failed'}
if($BuildOnly -or -not $RunTests){return}
. (Join-Path $PSScriptRoot 'tests/run-local.ps1')
