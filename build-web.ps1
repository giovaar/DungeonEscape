param([string]$RaylibWeb = $env:RAYLIB_WEB_LIB)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (!(Get-Command emcc -ErrorAction SilentlyContinue)) {
        Write-Host 'Falta emcc. Instala emsdk (https://emscripten.org/docs/getting_started/downloads.html), ejecuta emsdk install latest y emsdk activate latest, y abre emcmdprompt.bat.'
        exit 1
    }
    if (!$RaylibWeb -or !(Test-Path -LiteralPath $RaylibWeb -PathType Leaf)) {
        throw 'Indica la biblioteca raylib 5.5 compilada para PLATFORM_WEB mediante -RaylibWeb o RAYLIB_WEB_LIB. Consulta README.md.'
    }
    New-Item -ItemType Directory -Force dist/web | Out-Null
    $sources = (Get-ChildItem src/*.cpp).FullName
    $flags = @('-std=c++17','-O2','-fexceptions','-Iinclude','-Ivendor/raylib/include',
               '-sUSE_GLFW=3','-sALLOW_MEMORY_GROWTH=1','--preload-file','maps@/maps')
    if (Get-ChildItem assets -Recurse -File -Exclude .gitkeep -ErrorAction SilentlyContinue) {
        $flags += '--preload-file','assets@/assets'
    }
    & emcc @sources $RaylibWeb @flags -lc++ -o dist/web/index.html
    if ($LASTEXITCODE) { throw "Error de emcc ($LASTEXITCODE)" }
    Compress-Archive -Path dist/web/index.html,dist/web/index.js,dist/web/index.wasm,dist/web/index.data -DestinationPath dist/DungeonEscape-Web.zip -Force
    Write-Host 'OK dist/DungeonEscape-Web.zip'
} finally { Pop-Location }
