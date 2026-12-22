#include "Game.h"
#include "Constants.h"
#include "TouchControls.h"
#include <cmath>
#include <algorithm>

namespace {
using namespace cfg;

void centered(const char* text, int y, int size, Color color) {
    DrawText(text, (width - MeasureText(text, size)) / 2, y, size, color);
}

// Variación determinista para que la piedra no cambie entre cuadros.
void masonry(int x, int y, bool wall, int seed) {
    const int v = seed % 7;
    if (!wall) {
        DrawRectangle(x, y, 39, 39, ColorBrightness(stone, -0.39f + v * 0.012f));
        DrawRectangle(x + 2, y, 36, 2, Fade(steel, 0.09f));
        DrawRectangle(x + 6 + v * 3, y + 8 + v, 5, 2, Fade(ink, 0.38f));
        if (v == 2) DrawRectangle(x + 8, y + 26, 3, 3, Fade(steel, 0.18f));
        return;
    }
    DrawRectangle(x, y, 40, 38, {22, 24, 40, 255});
    for (int row = 0; row < 2; ++row) {
        int top = y + row * 15;
        Color face = ColorBrightness(stone, -0.16f + v * 0.028f - row * 0.12f);
        DrawRectangle(x, top, 39, 14, face);
        DrawRectangle(x + 1, top, 37, 2, Fade(steel, 0.35f));
        DrawRectangle(x + 2 + v * 4, top + 8, 6, 2, Fade(ink, 0.22f));
        if (row) DrawRectangle(x + 19, top, 2, 14, ink);
    }
    DrawRectangle(x + 1, y + 30, 37, 5, {36, 36, 55, 255});
}

void torch(int x, int y, float time) {
    const float wave = std::sin(time * 9 + x) + std::sin(time * 17 + y);
    DrawCircleGradient(x, y, 86 + wave * 5, {255, 131, 34, 106}, {244, 88, 20, 0});
    DrawRectangle(x - 5, y + 4, 10, 19, ink);
    DrawRectangle(x - 8, y + 4, 16, 5, {188, 100, 54, 255});
    DrawRectangle(x - 6, y - 7, 12, 11, ORANGE);
    DrawRectangle(x - 3, y - 15 + int(wave * 2), 6, 13, gold);
    DrawRectangle(x - 3, y - 5, 6, 9, ivory);
    DrawRectangle(x + 5, y - 22 + int(wave * 3), 2, 3, gold);
}

void portal(int x, int y, float time) {
    DrawCircleGradient(x, y, 82, {241, 170, 55, 133}, {250, 160, 24, 0});
    DrawRectangle(x - 16, y - 11, 32, 30, gold);
    DrawRectangle(x - 12, y - 17, 24, 8, gold);
    DrawRectangle(x - 12, y - 9, 24, 26, ink);
    DrawRectangle(x - 8, y - 13, 16, 6, ink);
    for (int i = 0; i < 3; ++i)
        DrawRectangle(x - 10 - i * 2, y + 7 + i * 4, 20 + i * 4, 3, steel);
    DrawPoly({float(x), y - 3 + 2 * std::sin(time * 3)}, 4, 6, 0, ivory);
}

void treasure(const WorldObject& item, float time) {
    const int x = item.x * tile + tile / 2, y = item.y * tile + tile / 2;
    constexpr Color oak{142, 69, 37, 255}, amber{199, 117, 42, 255};
    const auto rect = [=](int dx, int dy, int w, int h, Color color) {
        DrawRectangle(x + dx, y + dy, w, h, color);
    };
    if (item.type == ObjectType::Door) {
        rect(-20, -20, 4, 40, steel);
        rect(16, -20, 4, 40, steel);
        if (item.used) {
            rect(-16, 14, 32, 3, amber);
            return;
        }
        rect(-16, -20, 32, 40, ink);
        for (int i = -15; i < 16; i += 8) rect(i, -19, 6, 38, oak);
        for (int row : {-14, 9}) {
            rect(-16, row, 32, 5, stone);
            for (int pin : {-13, 10}) rect(pin, row + 1, 3, 3, steel);
        }
        rect(-5, -8, 10, 9, gold);
        rect(-3, -6, 6, 6, ink);
        rect(-7, -3, 14, 10, gold);
        rect(-2, -1, 4, 6, ink);
        return;
    }
    if (item.type == ObjectType::Chest) {
        int lid = item.used ? -16 : -10;
        rect(-16, lid, 32, 14 - lid, ink);
        rect(-14, lid + 2, 28, 8, oak);
        rect(-12, lid + 2, 24, 2, amber);
        if (item.used) rect(-12, -6, 24, 7, stone);
        rect(-14, 2, 28, 10, oak);
        for (int band : {-11, 8}) rect(band, 2, 3, 10, amber);
        rect(-14, 2, 28, 2, gold);
        if (!item.used) {
            rect(-4, -2, 8, 9, gold);
            rect(-1, 0, 2, 4, ink);
        }
        return;
    }
    if (item.used) return;
    const int bob = int(2 * std::sin(time * 4 + item.x));
    DrawEllipse(x, y + 11, 10, 3, Fade(ink, 0.6f));
    DrawCircleGradient(x, y, 25, {255, 178, 47, 76}, {255, 160, 28, 0});
    if (item.type == ObjectType::Key) {
        rect(-14, bob - 7, 14, 14, gold);
        rect(-11, bob - 4, 8, 8, ink);
        rect(-1, bob - 2, 16, 4, gold);
        rect(5, bob, 3, 6, gold);
        rect(11, bob, 4, 8, gold);
        rect(-12, bob - 7, 10, 2, ivory);
    } else {
        rect(-6, bob - 8, 12, 16, amber);
        rect(-8, bob - 5, 16, 10, amber);
        rect(-5, bob - 7, 10, 13, gold);
        rect(-7, bob - 4, 14, 8, gold);
        rect(-1, bob - 4, 2, 8, amber);
        rect(-5, bob - 5, 3, 5, ivory);
        if (std::sin(time * 5 + x) > 0.5f) {
            rect(6, bob - 12, 2, 8, ivory);
            rect(3, bob - 9, 8, 2, ivory);
        }
    }
}

void heart(int x, bool full) {
    constexpr const char* rows[] = {
        " ##  ## ", "########", "########", " ###### ",
        "  ####  ", "   ##   "
    };
    for (int r = 0; r < 6; ++r)
        for (int c = 0; c < 8; ++c)
            if (rows[r][c] == '#')
                DrawRectangle(x + c * 3, 20 + r * 3, 3, 3, full ? crimson : stone);
    DrawRectangle(x + 3, 23, 6, 3, full ? ivory : steel);
}

void spikes(int x, int y) {
    DrawRectangle(x - 18, y - 12, 36, 27, ink);
    DrawRectangle(x - 16, y + 9, 32, 3, stone);
    for (int dx : {-11, 0, 11}) {
        for (int i = 0; i < 4; ++i) {
            DrawRectangle(x + dx - i - 1, y - 10 + i * 5, i * 2 + 2, 5, steel);
            DrawRectangle(x + dx, y - 10 + i * 5, i + 1, 5, stone);
        }
        DrawRectangle(x + dx - 1, y - 12, 2, 6, crimson);
    }
}

void sentinel(Vector2 center, float time) {
    const int x = int(center.x), y = int(center.y);
    DrawEllipse(x, y + 13, 16, 5, Fade(BLACK, 0.65f));
    const int stride = int(3 * std::sin(time * 10));
    for (int side : {-1, 1}) {
        DrawRectangle(x + side * 6 - 4, y + 7 + side * stride, 8, 7, ink);
        DrawRectangle(x + side * 12 - 3, y - 16, 6, 11, gold);
        DrawRectangle(x + side * 13 - 2, y - 20, 4, 6, ivory);
    }
    DrawRectangle(x - 12, y - 14, 24, 24, ink);
    DrawRectangle(x - 10, y - 13, 20, 5, stone);
    DrawRectangle(x - 2, y - 15, 4, 9, steel);
    for (int dx : {-8, 3}) DrawRectangle(x + dx, y - 5, 5, 4, crimson);
    DrawRectangle(x - 13, y + 1, 26, 5, {145, 35, 52, 255});
    DrawRectangle(x - 3, y + 2, 6, 5, gold);
}

void adventurer(Vector2 pos, Hero hero) {
    const Color cloak[] = {blue, {25,157,132,255}, steel, {149,83,213,255}};
    const Color fabric = cloak[int(hero)];
    // Silueta de capucha azul, ojos, broche y botas a escala de dos píxeles.
    static constexpr const char* sprite[] = {
        "    ######    ","   #hhhhbb#   ","  #hhbbbbbd#  ","  #hbbbbbbd#  ",
        " #hbb####bbd# "," #bb######bd# "," #b##g##g##d# "," #db######bd# ",
        "  #dbbbbbbd#  ","  ##ddggdd##  "," #sb#dddd#bs# "," #db#bbbb#bd# ",
        " #dd#gggg#dd# ","  #dbbbbbbd#  "," #dbbd##dbbd# "," ###### ######",
        "   #ss# #ss#  ","   #### ####  "
    };
    const int x = int(std::round(pos.x)), y = int(std::round(pos.y));
    DrawEllipse(x, y + 15, 17, 5, Fade(BLACK, 0.54f));
    for (int r = 0; r < 18; ++r) {
        for (int c = 0; c < 14; ++c) {
            char p = sprite[r][c];
            if (p == ' ') continue;
            Color color = p == 'h' ? ColorBrightness(fabric, 0.38f) :
                          p == 'b' ? fabric : p == 'd' ? ColorBrightness(fabric, -0.48f) :
                          p == 's' ? steel : p == 'g' ? gold : ink;
            DrawRectangle(x - 14 + c * 2, y - 18 + r * 2, 2, 2, color);
        }
    }
}
void drawShrine(const Sanctuary& bank, int cursor, float time, bool failed) {
    for (int y = 0; y < 17; ++y)
        for (int x = 0; x < 25; ++x)
            masonry(x*40, y*40, y < 8, x*17 + y*31);
    DrawRectangle(0, 0, width, height, Fade(ink, 0.62f));
    centered("SANTUARIO DE HEROES", 46, 38, ivory);
    centered(TextFormat("Banco   /   %lld monedas", static_cast<long long>(bank.bankCoins)), 104, 22, gold);
    torch(145, 97, time);
    torch(855, 97, time);

    DrawCircleGradient(500, 345, 175, Fade(ORANGE, 0.42f), Fade(ORANGE, 0));
    DrawEllipse(500, 379, 53, 13, ink);
    for (int i = -3; i <= 3; ++i) {
        int h = 60 - std::abs(i)*11 + int(9*std::sin(time*7+i*2));
        DrawRectangle(495+i*10, 374-h, 10, h, ORANGE);
        DrawRectangle(496+i*10, 374-h/2, 8, h/2, gold);
        DrawRectangle(459+(i+3)*12, 374+8-std::abs(i)*3, 11, 8, stone);
        DrawRectangle(499+i*9, 295-int(std::fmod(time*43+(i+3)*27, 92.f)), 3, 4, gold);
    }
    for (int i = 0; i < int(heroes.size()); ++i) {
        const int x = 120 + i*190 + (i >= 2 ? 190 : 0);
        const Hero hero = Hero(i);
        const bool focus = cursor == i;
        const auto& stats = heroes[i];
        auto label = [x](const char* s, int y, int size, Color color) {
            DrawText(s, x-MeasureText(s,size)/2, y, size, color);
        };
        DrawRectangle(x-90, 191, 180, 243, Fade(ink, 0.8f));
        DrawRectangleLines(x-90, 191, 180, 243, focus ? gold : stone);
        if (focus) DrawCircleGradient(x, 306, 85, Fade(gold, 0.35f), Fade(gold, 0));
        label(stats.name, 217, 24, focus ? gold : ivory);
        DrawRectangle(x-48, 334, 96, 23, stone);
        DrawRectangle(x-55, 329, 110, 7, focus ? gold : steel);
        DrawRectangle(x-60, 354, 120, 5, steel);
        BeginMode2D(Camera2D{{float(x),293}, {0,0}, 0, 2});
        adventurer({0,0}, hero);
        EndMode2D();
        label(TextFormat("%i corazones", stats.hearts), 369, 16, ivory);
        label(hero == bank.selected ? "EQUIPADO" : bank.owns(hero) ? "EQUIPAR" :
              TextFormat("DESBLOQUEAR: %i", stats.price), 400, 15,
              bank.owns(hero) || bank.bankCoins >= stats.price ? gold : steel);
    }
    const char* traits[] = {"Espada corta   /   Velocidad normal",
        "Velocidad +20%   /   Dash: 20 de energia",
        "Espada +1   /   Bloqueo: 15 de energia   /   Velocidad -10%",
        "Proyectil arcano   /   Dispara en la direccion de la mirada"};
    centered(traits[cursor], 475, 21, ivory);
    const auto missing = heroes[cursor].price - bank.bankCoins;
    if (failed) centered("No se pudo guardar", 520, 18, crimson);
    else if (!bank.owns(Hero(cursor)) && missing > 0)
        centered(TextFormat("BLOQUEADO   /   Faltan %i monedas", int(missing)), 520, 18, gold);
    centered("A / D  Elegir      ENTER / ESPACIO  Comprar o equipar      H  Volver", 590, 19, steel);
}
} // namespace

void Game::draw() const {
    using namespace cfg;
    const float time = static_cast<float>(GetTime());
    ClearBackground(ink);
    if (screen == GameState::Shrine) {
        drawShrine(sanctuary(), cursor, time, saveFailed);
        return;
    }
    // Sacudida sutil de cámara al golpear, hacer parry o recibir daño.
    float shakeX = 0, shakeY = 0;
    if (trauma > 0.05f) {
        shakeX = std::sin(time * 63) * trauma;
        shakeY = std::cos(time * 47) * trauma;
    }
    auto follow = [](float pos, float size, float view) {
        return size <= view ? size / 2 : std::clamp(pos, view / 2, size - view / 2);
    };
    BeginMode2D(Camera2D{{width / 2.f, (height + hud) / 2.f},
        {follow(position().x, map.width() * tile, width) + shakeX, follow(position().y, map.height() * tile, height - hud) + shakeY}, 0, 1});
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            char c = map.cell(x, y);
            bool wall = c == '#' || c == 'T';
            masonry(x * tile, y * tile, wall, x * 13 + y * 31 + x * y);
            char above = map.cell(x, y - 1);
            if (!wall && (above == '#' || above == 'T'))
                DrawRectangle(x * tile, y * tile, tile, 8, Fade(ink, 0.45f));
        }
    }
    // La iluminación se aplica después del terreno para cubrir los vecinos.
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            int cx = x * tile + tile / 2, cy = y * tile + tile / 2;
            if (map.cell(x, y) == '^') spikes(cx, cy);
            if (map.cell(x, y) == 'T') torch(cx, cy, time);
            if (map.cell(x, y) == 'E') portal(cx, cy, time);
        }
    }
    for (const auto& item : map.objects()) treasure(item, time);
    for (const auto& enemy : patrols) {
        if (!enemy.alive()) continue;
        const Rectangle box = enemy.hitbox();
        if (enemy.isBoss()) DrawRectangleRounded(box, 0.3f, 6, MAROON);
        if (enemy.type() == EnemyType::Shadow || enemy.type() == EnemyType::Cultist) {
            const bool ghost = enemy.type() == EnemyType::Shadow;
            const char* sprite[] = {
                "    oo   ", "   ohho  ", "  ohhhho ", " oh....ho", " oh.gg.ho",
                "  ohhho  ", " oghhhgo ", "ohhggghho", "ohhhghhho", " ohhghho ",
                ghost ? " oho oho " : "ohgggggho", ghost ? " o    o  " : "ooooooooo"
            };
            const auto pos = enemy.position();
            const int top = int(pos.y) - 18 + (ghost ? int(3*std::sin(time*6)) : 0);
            for (int r = 0; r < 12; ++r) for (int c = 0; c < 9; ++c) {
                const char pixel = sprite[r][c];
                if (pixel == ' ') continue;
                Color color = pixel == 'g' ? (ghost ? SKYBLUE : gold) :
                              pixel == 'h' ? (ghost ? Color{113,65,181,190} : crimson) :
                              ghost ? Color{14,56,76,200} : ink;
                DrawRectangle(int(pos.x)-13+c*3, top+r*3, 3, 3, color);
            }
            if (enemy.pattern() == Pattern::Warning)
                DrawRing(pos, 20, 23, 0, 360, 24, gold);
        } else sentinel(enemy.position(), time);
        if (enemy.pattern() == Pattern::Warning) DrawRectangleLinesEx(box, 3, ORANGE);
        if (enemy.flashing()) DrawRectangleRounded(box, 0.4f, 6, Fade(WHITE, 0.8f));
        if (enemy.hp() < enemy.maxHp()) {
            DrawRectangle(box.x, box.y - 6, box.width, 3, ink);
            DrawRectangle(box.x, box.y - 6, box.width * enemy.hp() / enemy.maxHp(), 3, RED);
        }
    }
    for (const auto& shot : shots) {
        const Color glow = shot.hostile ? ORANGE : SKYBLUE;
        DrawCircleV(shot.position, shot.radius*2, Fade(glow, 0.32f));
        DrawCircleV(shot.position, shot.radius, glow);
        DrawCircleV(shot.position, shot.radius*0.55f, WHITE);
    }
    if (player.attacking()) {
        const float angle = player.facing() == Facing::Right ? 0 :
                            player.facing() == Facing::Down ? 90 :
                            player.facing() == Facing::Left ? 180 : 270;
        DrawRing(player.position(), 24, 33, angle - 30, angle + 30, 12, ivory);
    }
    if (player.isDashing()) {
        // Estela breve para comunicar el dash.
        DrawCircleV(player.position(), 17, Fade(ivory, 0.28f));
    }
    if (player.blocking()) {
        DrawCircleLinesV(player.position(), 20, Fade(blue, 0.85f));
        DrawCircleV(player.position(), 18, Fade(blue, 0.18f));
    }
    if (!player.invulnerable() || int(time * 12) % 2 == 0)
        adventurer(player.position(), player.heroType());
    for (const auto& spark : sparks) {
        const float t = spark.age / 0.3f;
        const float radius = 5 + 12 * t;
        for (int i = 0; i < 5; ++i) {
            const float angle = i * 2 * PI / 5;
            const Vector2 point{spark.position.x + std::cos(angle) * radius,
                                spark.position.y + std::sin(angle) * radius - 7 * t};
            DrawCircleV(point, 2 - t, Fade(spark.tint, 1 - t));
        }
    }
    // Textos flotantes de feedback.
    for (const auto& text : floating) {
        const float t = text.age / text.lifetime;
        const int measure = MeasureText(text.message.c_str(), 18);
        DrawText(text.message.c_str(), int(text.position.x) - measure / 2,
                 int(text.position.y) - int(20 * t), 18, Fade(text.tint, 1 - t));
    }
    EndMode2D();
    DrawRectangle(0, 0, width, hud, ink);
    DrawRectangle(0, hud - 2, width, 2, Fade(gold, 0.65f));
    static constexpr const char* names[] = {"Nivel 1: El Despertar", "Nivel 2: Las Catacumbas",
                                             "Nivel 3: La Cámara del Guardián"};
    DrawText(names[currentLevelIndex], 14, 5, 20, gold);
    for (int i = 0; i < player.stats().hearts; ++i) heart(335 + i * 32, i < player.health());
    DrawText(TextFormat("Monedas  %i", inventory().coins), 465, 20, 20, gold);
    DrawText(TextFormat("Llaves  %i", inventory().keys), 620, 20, 20, ivory);
    // Barra de stamina (esquina superior derecha).
    DrawText("Energia", 830, 5, 16, steel);
    DrawRectangle(830, 25, 150, 8, ink);
    DrawRectangle(830, 25, int(150 * player.staminaFraction()), 8, gold);
    DrawRectangleLines(829, 24, 152, 10, Fade(steel, 0.6f));
    DrawText("WASD Mover  Espacio/J Atacar  Shift/K Dash  Q/L Escudo  R Reiniciar  M Audio", 14, 44, 16, steel);
    for (const auto& enemy : patrols) {
        if (!enemy.isBoss() || !enemy.alive()) continue;
        DrawText("JEFE", 14, hud + 6, 16, ivory);
        DrawRectangle(65, hud + 10, 160, 8, ink);
        DrawRectangle(65, hud + 10, 160 * enemy.hp() / enemy.maxHp(), 8, RED);
        break;
    }
    if (needsKey() && screen == GameState::Playing) {
        DrawRectangle(360, hud + 8, 280, 38, ink);
        DrawRectangleLines(360, hud + 8, 280, 38, gold);
        centered("Necesitas una llave", hud + 17, 20, gold);
    }
    if (screen != GameState::Playing) {
        const bool lost = screen == GameState::GameOver;
        const bool title = screen == GameState::Title;
        DrawRectangle(0, 0, width, height, Fade(ink, 0.69f));
        DrawRectangle(140, 210, 720, 240, ink);
        DrawRectangleLines(149, 219, 702, 222, gold);
        const bool transition = screen == GameState::Transition;
        if (transition && saveFailed) centered("No se pudo guardar el progreso", 410, 16, crimson);
        centered(lost ? "FIN DE LA PARTIDA" : title ? "G I O    /    I" : transition ? names[currentLevelIndex] : TextFormat("%i niveles completados  /  %i monedas", currentLevelIndex + 1, inventory().coins), 250, 20, steel);
        centered(lost ? "HAS CAÍDO" : title ? "DUNGEON ESCAPE" : transition ? "Nivel completado" : "VICTORIA",
                 294, 60, lost ? crimson : ivory);
        centered(lost ? "R para reiniciar  /  ENTER para menú" :
                 title ? (progress.active ? "Nueva partida (Enter)  /  Continuar (C)" : "Nueva partida (Enter)") :
                 transition ? "Enter para continuar" : "Enter para volver al menú",
                 382, 24, gold);
        if (title) centered("H   /   Santuario de heroes", 412, 18, ivory);
        else if (!transition)
            centered(saveFailed ? "Error al guardar el banco" :
                     TextFormat("+%i monedas    /    Banco: %lld", inventory().coins,
                                static_cast<long long>(sanctuary().bankCoins)), 412, 18, gold);
        torch(181, 331, time);
        torch(819, 331, time);
    }
    if (showFPS) DrawFPS(12, hud + 6);
    if (touch::active()) touch::draw();
}
