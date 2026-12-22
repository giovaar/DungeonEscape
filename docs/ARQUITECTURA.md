# Arquitectura del prototipo

## Campaña y persistencia

`Game` mantiene el índice del mapa y las monedas con las que el jugador entró. Al alcanzar E en los mapas 1 y 2 congela la simulación en `Transition` y guarda el índice siguiente con el saldo actual. Enter carga ese mapa. R reconstruye objetos, jugador y enemigos conservando el saldo de entrada. La salida del tercer mapa activa `Victory`. La marca B crea al jefe con ocho puntos de salud.

`SaveSystem` usa flujos C++17 y una ruta inyectable. El archivo contiene tres enteros decimales separados por espacios: versión 1, índice de nivel (0–2) y monedas. La escritura cierra un archivo temporal antes de renombrarlo. La carga rechaza versiones desconocidas, datos incompletos, valores fuera de rango y texto sobrante. Una futura versión web podrá montar un sistema de archivos persistente y sincronizarlo con el navegador.

## Flujo de un cuadro

1. `main.cpp` localiza el mapa y ejecuta `Game::run`. Inicializa raylib a 1000 × 660 y fija el objetivo en 60 FPS. Traduce teclado a un valor `Input` y limita el tiempo de simulación a 100 ms tras una pausa.
2. `Game::update` en `Game.cpp` procesa inicio, partida y victoria. Durante la partida delega el movimiento y comprueba si el centro del jugador alcanzó la salida. Al reiniciar reconstruye al jugador desde el inicio.
3. `Game::draw` en `Renderer.cpp` lee el estado sin modificarlo. Dibuja terreno, iluminación, personaje, HUD y paneles. La cámara centra el nivel. Para mapas mayores que la ventana se necesitará seguimiento o ajuste de escala.
4. Al salir, `Game::run` cierra la ventana. Para WebAssembly habrá que compilar raylib para web, registrar el cuadro con Emscripten y precargar `maps/`.

## Modelo

- **GameMap** lee filas en un vector de cadenas. Rechaza archivos ausentes, símbolos desconocidos, filas vacías o desiguales e inicios o salidas ausentes o duplicados. El exterior es sólido.
- **Player** almacena su centro en píxeles. Normaliza la dirección y aplica 168 píxeles por segundo. Prueba una caja de 20 × 18 en pasos de hasta dos píxeles, primero en X y luego en Y. Un eje bloqueado deja libre el otro.
- **Constants.h** centraliza paleta, resolución, velocidad y tamaño de celda de 40 píxeles.

## Formato del nivel

Cada carácter ocupa una celda. Usa `#` para muro, `T` para muro con antorcha, `.` para suelo, `S` para inicio y `E` para salida. Los marcadores `K` (llave), `M` (moneda), `C` (cofre) y `D` (puerta) generan instancias de `WorldObject` sobre suelo. La posición se guarda en celdas.

## Fase 6 y ampliaciones

En cada subpaso por eje, `Player` consulta `GameMap::tryEnter` con la caja propuesta y su inventario. Primero se comprueban paredes y llaves necesarias. Si se permite el paso, cada objeto se procesa una sola vez. Una puerta consume una llave, una moneda suma una unidad y un cofre suma tres. Si falta una llave, el aviso dura 1,2 segundos desde el último intento.

Al reiniciar, `Game` restablece los objetos y reconstruye al jugador con las monedas de entrada y sin llaves. `Renderer.cpp` consulta el estado para dibujar los objetos y el HUD. Las pruebas de `tests/logic.cpp` se ejecutan sin enlazar la biblioteca gráfica.

## Fase 7

La marca `^` identifica pinchos transitables. Cada `X` define el origen de una patrulla horizontal que rebota al encontrar un muro, un límite o una puerta cerrada. La patrulla consulta `GameMap::blocked` sin recoger objetos.

Durante la partida, `Game::update` subdivide el tiempo en intervalos de hasta 1/60 s. Comprueba los pinchos en el centro del jugador y el contacto entre las cajas del jugador y el enemigo. `Player::TakeDamage` descuenta salud y protege durante 1,2 segundos incluso si el jugador permanece inmóvil.

Al perder el último corazón, `GameState::GameOver` detiene la simulación. R inicia otra partida y Enter vuelve al menú. Ambos restauran las patrullas, la salud, los temporizadores, el inventario y los objetos mediante `resetLevel`.

## Fase 8 (v0.2): combate de peso y pantalla completa responsive

`Player` añade stamina (`energy`), dash y escudo. `tryDash` consume 30 de stamina, impone una breve invulnerabilidad y un cooldown, y mueve al jugador a 520 px/s en la dirección del movimiento o de `facing`. `setBlocking` reduce la velocidad a la mitad; `guard(amount)` consume 25 de stamina por bloqueo y devuelve `Parry` si el impacto ocurre dentro de los primeros 0,20 s de levantar el escudo, `Blocked` después y `Hit` sin escudo. `Game` traduce el resultado en aturdimiento del enemigo, knockback, textos flotantes y sacudida de cámara (`trauma`).

El knockback de jugador y enemigo desplaza en pasos cortos consultando `GameMap::blocked`, por lo que respeta muros. Los cofres ya no suman monedas en `GameMap::tryEnter`; en su lugar devuelven `Contact::Chest` y es `Game::openChest` quien decide la recompensa según la salud (cura +1 corazón o monedas extra) y muestra el texto flotante.

La presentación usa una `RenderTexture2D` de resolución virtual fija (1000×660) escalada con letterbox (`Viewport.h`). `main.cpp` habilita `FLAG_WINDOW_RESIZABLE`, alterna pantalla completa con F11 o Alt+Enter y fusiona la entrada táctil opcional (`TouchControls.h`) solo cuando hay toques o en `__EMSCRIPTEN__`. Las pruebas de `tests/logic.cpp` verifican stamina, dash, escudo, parry, knockback y cofres sin enlazar raylib.
