#include "Constants.h"
#include "GameMap.h"
#include "Game.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>

static void testDanger() {
    const char* path = "build/hazards.txt";
    std::ofstream(path) << "SXDE";
    Game contact(path);
    contact.update(0, {{}, true});
    const auto& map = contact.level();
    Enemy patrol(map.enemySpawns().at(0));
    bool bouncedLeft = false, bouncedRight = false;
    for (int i = 0; i < 600; ++i) {
        const float before = patrol.position().x;
        patrol.update(1.0f / 60, map);
        const float x = patrol.position().x;
        assert(x >= 12 && x <= 68 && !map.blocked(patrol.hitbox()));
        if (before > 64 && x < before) bouncedLeft = true;
        if (before < 16 && x > before) bouncedRight = true;
    }
    assert(bouncedLeft && bouncedRight && map.objects().front().locked());
    contact.update(0.6f, {});
    assert(contact.hero().health() == 2 && contact.hero().invulnerable());

    // Un muro separa los pinchos de la patrulla para aislar el daño.
    std::ofstream(path) << "SMCKD^E#X..#";
    Game game(path);
    Enemy enclosed(game.level().enemySpawns().front());
    enclosed.update(1.2f, game.level());
    const float nearWall = enclosed.position().x;
    assert(nearWall > 420 && nearWall <= 428);
    enclosed.update(0.3f, game.level());
    assert(enclosed.position().x < nearWall);
    assert(!game.level().blocked(enclosed.hitbox()));
    for (bool menu : {false, true}) {
        if (game.state() == GameState::Title) game.update(0, {{}, true});
        game.update(5 * cfg::tile / cfg::speed, {{1, 0}});
        assert(game.level().onSpikes(game.position()));
        assert(game.hero().health() == 2 && game.hero().invulnerable());
        assert(game.inventory().coins == 4 && !game.level().blocked({160, 0, 40, 40}));
        game.update(1.0f, {});
        assert(game.hero().health() == 2);
        game.update(0.2f, {});
        assert(game.hero().health() == 1);
        game.update(1.3f, {});
        assert(game.state() == GameState::GameOver && game.hero().IsDead());
        const float stopped = game.enemies().front().position().x;
        game.update(0.4f, {{-1, 0}});
        assert(game.enemies().front().position().x == stopped);
        const auto spawn = game.level().enemySpawns().front();
        assert(stopped != spawn.x);
        game.update(0, {{}, menu, !menu});
        assert(game.state() == (menu ? GameState::Title : GameState::Playing));
        assert(game.hero().health() == 3 && !game.hero().invulnerable());
        assert(game.inventory().keys == 0 && game.inventory().coins == 0);
        assert(game.level().blocked({160, 0, 40, 40}));
        assert(game.enemies().size() == 1 && game.enemies().front().position().x == spawn.x);
        assert(game.position().x == game.level().spawn().x);
        for (const auto& item : game.level().objects()) assert(!item.used);
    }

    Player hero(game.level().spawn());
    GameMap arena(path);
    hero.TakeDamage(1);
    hero.TakeDamage(2);
    assert(hero.health() == 2);
    hero.move({}, 1.19f, arena);
    assert(hero.invulnerable());
    hero.move({}, 0.01f, arena);
    assert(!hero.invulnerable());
    hero.TakeDamage(5);
    assert(hero.IsDead() && hero.health() == 0);
    std::cout << "OK pinchos, invulnerabilidad, patrulla, derrota, reinicio y menu\n";
}

int main() {
    testDanger();
    assert(!SaveSystem::load("build/missing-checkpoint.txt"));
    for (auto record : {"", "1 1", "1 3 0", "2 1 0", "1 1 -4", "1 2 4extra", "abc"}) {
        std::ofstream("build/bad-save.txt") << record;
        assert(!SaveSystem::load("build/bad-save.txt"));
    }
    std::ofstream("build/combat.txt") << "SX#B.E";
    Game combat("build/combat.txt");
    combat.update(0, {{}, true});
    Input strike{};
    strike.attack = true;
    strike.direction = {1, 0};
    combat.update(0.01f, strike);
    assert(combat.enemies()[0].hp() == 1);
    strike.direction = {};
    for (int i = 0; i < 32; ++i) combat.update(0.01f, strike);
    assert(combat.hero().swingId() == 1 && combat.enemies()[0].hp() == 1);
    for (int i = 0; i < 25; ++i) combat.update(0.01f, strike);
    const Enemy& guard = combat.enemies()[0];
    assert(!guard.alive() && !guard.touches(guard.hitbox()));
    const Enemy& boss = combat.enemies()[1];
    assert(boss.hp() == 8 && boss.hitbox().width > guard.hitbox().width);
    combat.update(0.95f, {});
    assert(boss.pattern() == Pattern::Warning);
    combat.update(0.5f, {});
    assert(boss.pattern() == Pattern::Charge);
    combat.update(0.4f, {});
    assert(boss.pattern() == Pattern::Patrol);
    combat.update(0, {{}, false, true});
    for (const Enemy& enemy : combat.enemies()) {
        const Vector2 spawn = enemy.isBoss() ? combat.level().bossSpawns()[0] : combat.level().enemySpawns()[0];
        assert(enemy.alive() && enemy.hp() == enemy.maxHp());
        assert(enemy.position().x == spawn.x && enemy.position().y == spawn.y);
    }
    const auto invalid = [](const char* path) {
        try { GameMap map(path); }
        catch (const std::runtime_error&) { return true; }
        return false;
    };
    assert(invalid("build/missing-map.txt"));
    for (auto input : {"", "S.\nE", "S?E", "S.S", "EE", "SSE", "SEE"}) {
        std::ofstream("build/invalid.txt") << input;
        assert(invalid("build/invalid.txt"));
    }
    GameMap map("maps/level1.txt");
    assert(map.blocked({-1, 10, 1, 1}));
    assert(map.blocked({120, 0, 20, 20}));
    assert(!map.blocked({40, 40, 40, 40}));
    Player diagonal(map.spawn());
    diagonal.move({1, 1}, 0.25f, map);
    auto p = diagonal.position();
    assert(std::abs(std::hypot(p.x - 100, p.y - 100) - 42) < 0.01f);
    Player wall(map.spawn());
    wall.move({-1, 0}, 1, map);
    assert(wall.position().x >= 50 && wall.position().x < 52);
    wall.move({-1, 1}, 0.25f, map);
    assert(wall.position().y > 129 && !map.blocked(wall.hitbox()));

    // Recorrido completo con pasos de tiempo distintos, sin teletransporte.
    for (int fps : {30, 60, 144}) {
        const char* save = "build/campaign.txt";
        Game game("maps/level1.txt", save);
        assert(game.state() == GameState::Title);
        game.update(0, {{}, true});
        assert(game.state() == GameState::Playing);
        auto checkReset = [&]() {
            assert(game.inventory().coins == 0 && game.inventory().keys == 0);
            assert(!game.needsKey());
            assert(game.level().objects().size() == 6);
            for (const auto& item : game.level().objects()) assert(!item.used);
            assert(game.level().blocked({800, 160, 40, 40}));
        };
        checkReset();
        auto walk = [&](int dx, int dy) {
            float duration = (std::abs(dx) + std::abs(dy)) * cfg::tile / cfg::speed;
            int frames = static_cast<int>(std::ceil(duration * fps));
            for (int i = 0; i < frames; ++i) {
                game.update(duration / frames, {{float(dx), float(dy)}});
                const auto pos = game.position();
                assert(!game.level().blocked({pos.x - 10, pos.y - 9, 20, 18}));
            }
        };
        walk(0, 1);
        walk(1, 0);
        walk(0, 9);
        walk(-1, 0);
        assert(game.inventory().coins == 3);
        walk(1, 0);
        walk(-1, 0);
        assert(game.inventory().coins == 3);
        walk(1, 0);
        walk(0, -9);
        walk(2, 0);
        assert(game.inventory().coins == 4);
        walk(-2, 0);
        walk(6, 0);
        assert(game.inventory().coins == 4);
        walk(0, -1);
        walk(4, 0);
        walk(0, 5);
        walk(1, 0);
        // Esperar a que el guardia deje libre el cruce antes de avanzar.
        assert(game.enemies().size() == 1);
        const auto clear = [&]() {
            return game.enemies().front().position().x < game.position().x - 60;
        };
        for (int frame = 0; frame < fps * 6 && !clear(); ++frame)
            game.update(1.0f / fps, {});
        assert(clear());
        walk(0, 5);
        walk(6, 0);
        assert(game.inventory().coins == 6);
        walk(0, -10);
        assert(game.state() == GameState::Playing && game.needsKey());
        assert(game.position().y >= 209 && game.position().y < 211);
        assert(game.level().blocked({800, 160, 40, 40}));
        game.update(1.5f, {});
        assert(!game.needsKey());
        // Volver al centro de la fila de la llave tras chocar con la puerta.
        game.update((500 - game.position().y) / cfg::speed, {{0, 1}});
        walk(2, 0);
        assert(game.inventory().keys == 1);
        walk(-2, 0);
        walk(2, 0);
        assert(game.inventory().keys == 1);
        walk(-2, 0);
        walk(0, -10);
        assert(game.inventory().keys == 0 && game.inventory().coins == 6);
        assert(!game.level().blocked({800, 160, 40, 40}));
        for (const auto& item : game.level().objects()) assert(item.used);
        walk(1, 0);

        assert(game.state() == GameState::Transition && map.atExit(game.position()));
        auto saved = SaveSystem::load(save);
        assert(saved && saved->level == 1 && saved->coins == 6);
        Game resumed("maps/level1.txt", save);
        Input resume{};
        resume.resume = true;
        resumed.update(0, resume);
        assert(resumed.state() == GameState::Playing && resumed.inventory().coins == 6);
        assert(resumed.enemies().size() == 2);
        game.update(0, {{}, true});
        walk(3, 0);
        assert(game.inventory().coins == 7);
        game.update(0, {{}, false, true});
        assert(game.inventory().coins == 6);
        walk(20, 0);
        assert(game.state() == GameState::Transition && game.inventory().coins == 7);
        saved = SaveSystem::load(save);
        assert(saved && saved->level == 2 && saved->coins == 7);
        game.update(0, {{}, true});
        assert(game.enemies().size() == 1 && game.enemies()[0].isBoss());
        walk(20, 0);
        assert(game.state() == GameState::Victory && game.inventory().coins == 8);
        game.update(0, {{}, true});
        assert(game.state() == GameState::Title);
        game.update(0, {{}, true});
        checkReset();
        assert(map.cell(2, 2) == 'S');
    }
    std::cout << "OK campaña de tres niveles, guardado, continuación, reinicio y victoria a 30/60/144 FPS\n";
}

