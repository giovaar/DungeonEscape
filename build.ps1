param([switch]$SoloCompilar, [switch]$Pruebas)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force build | Out-Null
    $flags = @('-std=c++17','-Wall','-Wextra','-Werror','-O2','-Iinclude','-Ivendor/raylib/include')
    $logic = @('src/DungeonGenerator.cpp','src/SaveSystem.cpp','src/GameMap.cpp','src/Player.cpp','src/Game.cpp','src/Enemy.cpp')
    $libs = @('-Lvendor/raylib/lib','-lraylib','-lopengl32','-lgdi32','-lwinmm')
    & g++ @flags @logic src/main.cpp src/Renderer.cpp src/AudioManager.cpp @libs -o build/DungeonEscape.exe
    if ($LASTEXITCODE) { throw "Error de compilacion ($LASTEXITCODE)" }
    Write-Host 'OK build/DungeonEscape.exe'
    if ($Pruebas) {
        & g++ @flags @logic tests/logic.cpp -o build/tests.exe
        if ($LASTEXITCODE) { throw 'Error compilando pruebas' }
        & ./build/tests.exe
        if ($LASTEXITCODE) { throw 'Fallo en pruebas' }
    } elseif (!$SoloCompilar) {
        & ./build/DungeonEscape.exe
        if ($LASTEXITCODE) { throw "El juego termino con error ($LASTEXITCODE)" }
    }
} finally { Pop-Location }
