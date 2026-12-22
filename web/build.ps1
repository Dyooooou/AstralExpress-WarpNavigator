param([string]$RaylibRoot = 'C:\raylib')
$ErrorActionPreference = 'Stop'
$src = Join-Path $RaylibRoot 'raylib\src'
$resources = Join-Path $RaylibRoot 'raylib\examples\text\resources'
$sdk = Join-Path $RaylibRoot 'emsdk'
$emcc = Join-Path $sdk 'upstream\emscripten\emcc.bat'
$dist = Join-Path $PSScriptRoot 'dist'
$oldPython = $env:EMSDK_PYTHON
Push-Location (Split-Path $PSScriptRoot)
try {
    $env:EMSDK_PYTHON = (Get-ChildItem "$sdk\python\*\python.exe" | Select-Object -First 1).FullName
    New-Item -ItemType Directory -Force -Path $dist | Out-Null
    & $emcc main.c flight.c energy.c pilot.c -std=c99 -O2 -Wall -Wextra -DPLATFORM_WEB -I "$src" "$src\libraylib.web.a" `
        -sUSE_GLFW=3 -sSTACK_SIZE=2097152 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web `
        --embed-file "$resources\anonymous_pro_bold.ttf@anonymous_pro_bold.ttf" -o "$dist\game.js"
    if ($LASTEXITCODE -ne 0) { throw 'Web compilation failed.' }
    Copy-Item "$PSScriptRoot\index.html" $dist
    Copy-Item "$RaylibRoot\raylib\LICENSE" "$dist\raylib-license.txt"
    # Use the SIL OFL 1.1 text bundled with raylib and the copyright from Anonymous Pro.
    $license = Get-Content "$resources\DotGothic16-Regular_OFL.txt" | Select-Object -Skip 1
    @('Copyright (c) 2009, Mark Simonson (http://www.ms-studio.com), with Reserved Font Name Anonymous Pro.') + $license |
        Set-Content "$dist\font-license.txt" -Encoding utf8
} finally {
    $env:EMSDK_PYTHON = $oldPython
    Pop-Location
}
