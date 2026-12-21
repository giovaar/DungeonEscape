$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    & ./build.ps1 -SoloCompilar
    $out = 'dist/windows'
    New-Item -ItemType Directory -Force $out | Out-Null
    Copy-Item build/DungeonEscape.exe $out
    Copy-Item maps $out -Recurse -Force
    if (Get-ChildItem assets -Recurse -File -Exclude .gitkeep -ErrorAction SilentlyContinue) {
        Copy-Item assets $out -Recurse -Force
    }
    Copy-Item vendor/raylib/LICENSE "$out/LICENSE-raylib.txt"
    @(
        'GIO | Dungeon Escape C++'
        'Extrae el ZIP completo y ejecuta DungeonEscape.exe.'
        'Enter: nueva partida, siguiente nivel o volver al menu. C: continuar.'
        'WASD o flechas: mover. Espacio o J: espada. R: reiniciar el nivel.'
        'M: silenciar o activar audio. F3: mostrar FPS. Esc: salir.'
        'Al completar los dos primeros niveles se actualiza savegame.txt.'
    ) | Set-Content "$out/README-JUGAR.txt" -Encoding UTF8
    $files = @("$out/DungeonEscape.exe","$out/maps","$out/LICENSE-raylib.txt","$out/README-JUGAR.txt")
    if (Test-Path "$out/assets") { $files += "$out/assets" }
    Compress-Archive -Path $files -DestinationPath dist/DungeonEscape-Windows.zip -Force
    Write-Host 'OK dist/DungeonEscape-Windows.zip'
} finally { Pop-Location }
