# GIO | Dungeon Escape C++

Aventura de fantasía oscura en perspectiva cenital. Cruza tres mazmorras, reúne monedas y decide si combates al guardián o esquivas su carga para alcanzar el portal. El proyecto evoluciona del juego de consola [FirstGame](https://github.com/giovaar/FirstGame).

## Características de la v0.2

- Pantalla completa responsive: el juego renderiza en una `RenderTexture2D` de resolución virtual fija (1000×660) y se escala con letterbox al cambiar el tamaño de la ventana (`F11` o `Alt+Enter` alterna pantalla completa).
- Combate tipo Souls: stamina con regeneración, **dash** con invulnerabilidad y cooldown, y **escudo** con bloqueo y **parry** que aturde al enemigo.
- Game feel: knockback con colisiones, sacudida de cámara, textos flotantes de feedback y cofres que curan al herido o entregan monedas extra a salud completa.
- Capa opcional de controles táctiles (D-pad, atacar, dash, escudo) que se activa con entrada táctil o en WebAssembly.

## Características de la v0.1

- **El Despertar** introduce las patrullas y las puertas con llave. **Las Catacumbas** combina trampas y salas vigiladas. **La Cámara del Guardián** culmina en una arena abierta.
- La espada corta golpea en cuatro direcciones. Los enemigos muestran el daño recibido y el jefe anuncia sus cargas.
- La campaña guarda automáticamente el nivel siguiente y las monedas al completar los dos primeros mapas. En Windows el progreso reside en `savegame.txt`. En el navegador dura la sesión.
- El terreno, los personajes y las partículas se dibujan con raylib. El audio admite efectos WAV opcionales en `assets/sounds/`.

## Controles

| Tecla | Acción |
| --- | --- |
| WASD o flechas | Moverse |
| Espacio o J | Atacar |
| Shift o K | Dash / esquiva (consume stamina) |
| Q o L (mantener) | Escudo / bloqueo (parry en el primer instante) |
| F11 o Alt+Enter | Alternar pantalla completa / ventana |
| Enter | Nueva partida, avanzar tras completar un nivel o volver al menú |
| C | Continuar un guardado desde el menú |
| R | Reiniciar el nivel durante la partida o tras una derrota |
| M / F3 | Silenciar el audio / mostrar los FPS |
| Esc | Cerrar el juego en Windows |

## Windows x64

Con PowerShell y TDM-GCC 10.3.0 x64 (`g++` en el PATH), ejecuta desde la raíz:

```powershell
.\build.ps1              # Compilar y jugar
.\build.ps1 -Pruebas     # Compilar y ejecutar las pruebas sin ventana
.\package-windows.ps1    # Crear dist/DungeonEscape-Windows.zip
```

La cabecera y la biblioteca estática de raylib 5.5 para Windows se incluyen en `vendor/raylib/`. Para jugar desde el paquete, extrae el ZIP completo y abre `DungeonEscape.exe`.

## Navegador e itch.io

Instala y activa emsdk. Desde su terminal, usa una biblioteca estática de raylib **5.5 para WebAssembly**, compilada con el mismo SDK para `PLATFORM_WEB` y GLFW 3. Indica su ruta mediante el parámetro del script o la variable `RAYLIB_WEB_LIB`. [Instalación de Emscripten](https://emscripten.org/docs/getting_started/downloads.html)

```powershell
.\build-web.ps1 -RaylibWeb C:\raylib-web\libraylib.a
emrun dist/web/index.html
```

El script precarga los mapas y los recursos disponibles y genera `dist/DungeonEscape-Web.zip` con `index.html` en la raíz. En itch.io selecciona **HTML**, sube ese ZIP y configura el área de juego a **1000 × 660**. [Publicar juegos HTML5 en itch.io](https://itch.io/docs/creators/html5)

## Arquitectura

`Game` coordina la campaña, `GameMap` carga los mapas de texto y `Player` y `Enemy` resuelven movimiento y combate. `SaveSystem` valida los puntos de control. El bucle de plataforma de `main.cpp` conecta la entrada con el renderizado y el audio. Las pruebas de `tests/logic.cpp` ejercitan la simulación sin abrir dispositivos. [Arquitectura del proyecto](docs/ARQUITECTURA.md)
