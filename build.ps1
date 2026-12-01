param(
    [switch]$NoRun
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

# The latest intended Windows implementation lives on the P10 capability line.
# Its reference EWA is retained at prototypes/09d for historical continuity.
$prototype = '09d'
$buildDir = Join-Path $root "build\$prototype"
$exe = Join-Path $buildDir 'prototype.exe'
$sources = @(
    'prototypes/09d/main.cpp'
    'runtime/response.cpp'
    'runtime/request.cpp'
    'runtime/dispatcher.cpp'
    'runtime/capabilities/capabilities.cpp'
    'runtime/capabilities/close.cpp'
    'runtime/capabilities/sirs.cpp'
    'runtime/capabilities/filesystem.cpp'
    'runtime/capabilities/cache.cpp'
    'runtime/capabilities/process.cpp'
    'runtime/capabilities/utilities.cpp'
    'runtime/ipc/bus.cpp'
    'runtime/filesystem/filesystem.cpp'
    'runtime/cache/cache.cpp'
    'runtime/process/process.cpp'
    'runtime/utilities/utilities.cpp'
    'runtime/windows_backend.cpp'
)

New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
Get-ChildItem -LiteralPath $buildDir -Filter '*.obj' -File -ErrorAction SilentlyContinue | Remove-Item -Force
if (Test-Path -LiteralPath $exe) { Remove-Item -LiteralPath $exe -Force }

$flags = @('/nologo', '/EHsc', '/std:c++17', '/DUNICODE', '/D_UNICODE', '/Iexternal/webview2/include')
$objects = [System.Collections.Generic.List[string]]::new()
foreach ($source in $sources) {
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
        throw "Required source file is missing: $source"
    }
    # Stable descriptive object names make missing compile steps visible.
    $object = Join-Path $buildDir (($source -replace '[^A-Za-z0-9]+', '_').Trim('_') + '.obj')
    Write-Host "Compiling: $source"
    & cl.exe @flags /c $source "/Fo$object"
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed ($LASTEXITCODE): $source" }
    if (-not (Test-Path -LiteralPath $object -PathType Leaf)) { throw "Compiler did not produce expected object: $object" }
    $objects.Add($object)
}

Write-Host 'Linking x64 prototype...'
$linkArgs = @('/NOLOGO') + $objects.ToArray() + @(
    '/LIBPATH:external/webview2/x64', 'WebView2LoaderStatic.lib',
    'dcomp.lib', 'user32.lib', 'gdi32.lib', 'ole32.lib', 'shell32.lib',
    'windowscodecs.lib', 'advapi32.lib', 'crypt32.lib', 'wevtapi.lib',
    "/OUT:$exe"
)
& link.exe @linkArgs
if ($LASTEXITCODE -ne 0) { throw "Link failed ($LASTEXITCODE)" }
Write-Host "BUILD SUCCESS: $exe"

if (-not $NoRun) {
    Write-Host 'Launching reference EWA...'
    Start-Process -FilePath $exe -WorkingDirectory $root
}
