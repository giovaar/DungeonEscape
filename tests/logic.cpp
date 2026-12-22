#include "Constants.h"
#include "GameMap.h"
#include "Game.h"
#include <cassert>
#include <algorithm>
#include <queue>
#include "DungeonGenerator.h"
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
        assert(game.inventory().coins == 7 && !game.level().blocked({160, 0, 40, 40}));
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

static void testStaminaDashBlock() {
    std::ofstream("build/arena.txt") << "S..........E";
    GameMap arena("build/arena.txt");

    const auto advance = [&](Player& hero, float seconds) {
        const int frames = static_cast<int>(std::ceil(seconds * 60));
        for (int i = 0; i < frames; ++i) hero.move({0, 0}, 1.0f / 60, arena);
    };

    // Consumo y regeneración de stamina.
    Player hero(arena.spawn());
    assert(hero.stamina() == Player::maxStamina);
    assert(hero.tryDash({1, 0}));
    assert(hero.stamina() == Player::maxStamina - Player::dashCost);
    assert(hero.isDashing() && hero.invulnerable());
    advance(hero, Player::dashTime);
    assert(!hero.isDashing() && !hero.invulnerable());
    assert(hero.stamina() == Player::maxStamina - Player::dashCost); // sin regeneración durante el dash
    advance(hero, 1.0f);
    assert(hero.stamina() > Player::maxStamina - Player::dashCost);
    advance(hero, 2.0f);
    assert(hero.stamina() == Player::maxStamina); // tope

    // Cooldown del dash.
    assert(hero.tryDash({1, 0}));
    assert(!hero.tryDash({1, 0})); // en cooldown
    advance(hero, Player::dashCooldownTime);
    assert(hero.tryDash({0, 0})); // sin dirección usa la orientación
    advance(hero, 3.0f);
    assert(hero.stamina() == Player::maxStamina);

    // Escudo: parry en la ventana inicial y bloqueo después.
    Player shield(arena.spawn());
    assert(shield.guard(1) == GuardResult::Hit); // sin escudo recibe el golpe
    shield.setBlocking(true);
    assert(shield.blocking());
    assert(shield.guard(1) == GuardResult::Parry);
    assert(shield.stamina() == Player::maxStamina - Player::blockCost);
    shield.move({0, 0}, Player::guardRecovery + Player::parryWindow + 0.1f, arena);
    assert(shield.guard(1) == GuardResult::Blocked);
    assert(shield.stamina() == Player::maxStamina - 2 * Player::blockCost);
    std::cout << "OK stamina, dash con invulnerabilidad y cooldown, escudo y parry\n";
}

static void testKnockback() {
    std::ofstream("build/knock.txt") << "#SE";
    GameMap map("build/knock.txt");
    Player hero(map.spawn());
    const float before = hero.position().x;
    hero.knockback({-1, 0}, map); // empujado contra el muro izquierdo
    assert(hero.position().x > 30 && hero.position().x < before);
    assert(!map.blocked(hero.hitbox()));

    Enemy foe(map.spawn());
    foe.knockback({-1, 0}, map);
    assert(!map.blocked(foe.hitbox()));
    std::cout << "OK knockback sin atravesar paredes\n";
}

static void testParryStunsAndBlocks() {
    std::ofstream("build/parry.txt") << "XSE";
    Game game("build/parry.txt");
    game.update(0, {{}, true});
    // El enemigo (X, a la izquierda) avanza hacia el jugador.
    for (int i = 0; i < 9; ++i) game.update(1.0f / 60, {});
    Input guard{};
    guard.block = true;
    bool stunned = false;
    for (int i = 0; i < 60 && !stunned; ++i) {
        game.update(1.0f / 60, guard);
        for (const auto& enemy : game.enemies()) if (enemy.stunned()) stunned = true;
    }
    assert(stunned);
    assert(game.hero().health() == Player::maxHealth); // el parry evita el daño
    const float px = game.enemies().front().position().x;
    game.update(0.3f, guard);
    assert(game.enemies().front().stunned()); // sigue aturdido
    assert(std::abs(game.enemies().front().position().x - px) < 0.001f); // no se mueve
    std::cout << "OK parry aturde al enemigo y el bloqueo evita el daño\n";
}

static void testChestRewards() {
    // Cofre a salud completa -> monedas extra.
    std::ofstream("build/chest.txt") << "SCE";
    {
        Game game("build/chest.txt");
        game.update(0, {{}, true});
        game.update(2 * cfg::tile / cfg::speed, {{1, 0}});
        assert(game.inventory().coins == 6);
        assert(game.hero().health() == Player::maxHealth);
    }
    // Cofre con el jugador herido -> cura un corazón además de dar monedas.
    std::ofstream("build/chest.txt") << "S^CE";
    {
        Game game("build/chest.txt");
        game.update(0, {{}, true});
        game.update(3 * cfg::tile / cfg::speed, {{1, 0}});
        assert(game.hero().health() == Player::maxHealth); // herido 2 -> curado 3
        assert(game.inventory().coins == 3);
    }
    std::cout << "OK cofre cura al herido y da monedas extra a salud completa\n";
}

static void testShrine() {
    const char* save = "build/shrine.txt";
    const char* path = "build/heroes.txt";
    std::ofstream(save) << "1 2 17";
    auto old = SaveSystem::load(save);
    assert(old && old->active && old->level == 2 && old->coins == 17);
    assert(old->profile.owns(Hero::Errante) && old->profile.bankCoins == 0);
    for (auto bad : {"2 0 0 -1 1 0 0", "2 0 0 5 1 3 1", "2 0 0 5 31 0 1", "2 0 0 5 1 -1 1"}) {
        std::ofstream(save) << bad;
        assert(!SaveSystem::load(save));
    }
    Sanctuary bank;
    assert(!bank.equip(Hero::Picara) && bank.unlocked == 1);
    bank.bankCoins = 155;
    assert(bank.equip(Hero::Picara) && bank.bankCoins == 130);
    assert(bank.equip(Hero::Errante) && bank.equip(Hero::Picara) && bank.bankCoins == 130);
    assert(SaveSystem::save(save, {1, 7, bank}));
    std::ofstream(path) << "S...X.E";
    Input h{}, right{}, enter{};
    h.shrine = true;
    right.select = 1;
    enter.enter = true;
    Game game(path, save);
    game.update(0, h);
    assert(game.state() == GameState::Shrine);
    game.update(0, right);
    game.update(0, enter);
    game.update(0, enter);
    auto loaded = SaveSystem::load(save);
    assert(loaded && loaded->profile.bankCoins == 80 && loaded->profile.unlocked == 7);
    assert(loaded->level == 1 && loaded->coins == 7);
    Game knight(path, save);
    knight.update(0, enter);
    assert(knight.hero().health() == 4 && knight.hero().stats().swordDamage == 2);
    game.update(0, right);
    game.update(0, enter);
    game.update(0, h);
    assert(game.state() == GameState::Title);
    for (auto layout : {"S...X.E", "S.#.X.E", "S.D.X.E"}) {
        std::ofstream(path) << layout;
        Game mage(path, save);
        mage.update(0, enter);
        assert(mage.sanctuary().bankCoins == 0 && mage.sanctuary().unlocked == 15);
        assert(mage.hero().health() == 2 && mage.hero().heroType() == Hero::Mago);
        Input fire{};
        fire.attack = true;
        fire.direction.x = 1;
        mage.update(0.01f, fire);
        assert(mage.projectiles().size() == 1 && !mage.projectiles().front().hostile);
        // El guardia puede alejarse durante la trayectoria del proyectil.
        mage.update(0.9f, {});
        assert(mage.projectiles().empty());
        assert(mage.enemies().front().hp() == (layout[2] == '.' ? 1 : 2));
    }
    for (bool death : {false, true}) {
        std::ofstream(path) << (death ? "SM^..E" : "SME");
        Game run(path, save);
        run.update(0, enter);
        run.update(80.f / cfg::speed, {{1,0}});
        run.update(3, {});
        assert(run.state() == (death ? GameState::GameOver : GameState::Victory));
        auto end = SaveSystem::load(save);
        assert(end && !end->active && end->profile.bankCoins == (death ? 2 : 1));
    }
    std::cout << "OK Santuario, compras, guardado, heroes y depositos\n";
}

static void testRangedCombat() {
    std::ofstream("build/aggro.txt") << "S...E\n.....\nX...F";
    GameMap arena("build/aggro.txt");
    Enemy guard(arena.enemySpawns().front());
    Enemy shadow(arena.shadowSpawns().front(), EnemyType::Shadow);
    guard.update(0.2f, arena, arena.spawn());
    shadow.update(0.2f, arena, {180,20});
    assert(guard.position().y < 100 && shadow.position().y < guard.position().y);
    assert(shadow.hp() == 1);

    for (char obstacle : {'#', 'D'}) {
        std::ofstream("build/ranged.txt") << "A...S." << obstacle << "E";
        for (int mode = 0; mode < 4; ++mode) {
            Game game("build/ranged.txt");
            game.update(0, {{}, true});
            game.update(1.5f, {});
            assert(game.enemies().front().pattern() == Pattern::Warning);
            assert(game.projectiles().empty());
            game.update(0.8f, {});
            assert(game.projectiles().size() == 1);
            Input defense{};
            defense.block = mode == 1;
            game.update(0.16f, defense);
            defense.block = mode == 1 || mode == 2;
            defense.dash = mode == 3;
            if (defense.dash) defense.direction = {-1,0};
            game.update(0.13f, defense);
            assert(game.hero().health() == (mode == 0 ? 2 : 3));
            if (defense.block) {
                assert(game.hero().stamina() == 100 - Player::blockCost);
                assert(!game.texts().empty());
                assert(game.texts().back().message == (mode == 1 ? "BLOQUEADO" : "PARRY!"));
            }
            if (defense.dash) {
                assert(game.projectiles().size() == 1);
                assert(game.projectiles().front().position.x > game.position().x);
                game.update(0.4f, {});
                assert(game.hero().health() == 3);
            }
            assert(game.projectiles().empty());
        }
    }
}

static void testGenerator() {
    for (int floor = 1; floor <= 3; ++floor) {
        for (std::uint32_t seed = 0; seed < 128; ++seed) {
            auto grid = DungeonGenerator::generate(floor, seed);
            assert(grid == DungeonGenerator::generate(floor, seed));
            assert(grid != DungeonGenerator::generate(floor, seed + 1));
            GameMap map(grid);
            std::string cells;
            for (const auto& row : grid) cells += row;
            auto count = [&](char c) { return std::count(cells.begin(), cells.end(), c); };
            assert(int(map.shadowSpawns().size()) == count('F'));
            assert(int(map.cultistSpawns().size()) == count('A'));
            assert(count('S') == 1 && count('E') == 1 && count('C') >= 1);
            assert(count('X') >= 1 && count('T') && count('^') && count('M'));
            assert(count('K') == (floor < 3) && count('D') == (floor < 3));
            assert(count('B') == (floor == 3));
            assert(map.bossSpawns().size() == (floor == 3 ? 1u : 0u));
            assert(!map.enemySpawns().empty());
            auto reachable = [&](bool unlocked) {
                const int width = map.width();
                std::queue<int> pending;
                pending.push(static_cast<int>(cells.find('S')));
                std::vector<bool> seen(cells.size());
                std::string found;
                while (!pending.empty()) {
                    int p = pending.front();
                    pending.pop();
                    if (seen[p]) continue;
                    seen[p] = true;
                    char c = cells[p];
                    if (c == '#' || c == 'T' || (c == 'D' && !unlocked)) continue;
                    assert(p % width > 0 && p % width < width - 1);
                    assert(p >= width && p < width * (map.height() - 1));
                    found += c;
                    for (int delta : {-1, 1, -width, width}) pending.push(p + delta);
                }
                return found;
            };
            auto closed = reachable(false);
            assert(closed.find('C') != std::string::npos);
            if (floor < 3) {
                assert(closed.find('K') != std::string::npos);
                assert(closed.find('E') == std::string::npos);
            }
            auto open = reachable(true);
            assert(open.find('E') != std::string::npos);
            assert(open.size() == cells.size() - count('#') - count('T'));
        }
    }
    Game game;
    game.update(0, {{}, true});
    auto layout = [&]() {
        std::string result;
        for (int y = 0; y < game.level().height(); ++y)
            for (int x = 0; x < game.level().width(); ++x)
                result += game.level().cell(x,y);
        return result;
    };
    const auto original = layout();
    assert(game.level().enemySpawns().size() >= 2);
    game.update(0, {{}, false, true});
    assert(original == layout());
}

int main() {
    testShrine();
    testRangedCombat();
    testGenerator();
    testDanger();
    testStaminaDashBlock();
    testKnockback();
    testParryStunsAndBlocks();
    testChestRewards();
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
        assert(game.inventory().coins == 6);
        walk(1, 0);
        walk(-1, 0);
        assert(game.inventory().coins == 6);
        walk(1, 0);
        walk(0, -9);
        walk(2, 0);
        assert(game.inventory().coins == 7);
        walk(-2, 0);
        walk(6, 0);
        assert(game.inventory().coins == 7);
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
        assert(game.inventory().coins == 9);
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
        assert(game.inventory().keys == 0 && game.inventory().coins == 9);
        assert(!game.level().blocked({800, 160, 40, 40}));
        for (const auto& item : game.level().objects()) assert(item.used);
        walk(1, 0);

        assert(game.state() == GameState::Transition && map.atExit(game.position()));
        auto saved = SaveSystem::load(save);
        assert(saved && saved->level == 1 && saved->coins == 9);
        Game resumed("maps/level1.txt", save);
        Input resume{};
        resume.resume = true;
        resumed.update(0, resume);
        assert(resumed.state() == GameState::Playing && resumed.inventory().coins == 9);
        assert(resumed.enemies().size() == 2);
        game.update(0, {{}, true});
        walk(3, 0);
        assert(game.inventory().coins == 10);
        game.update(0, {{}, false, true});
        assert(game.inventory().coins == 9);
        walk(20, 0);
        assert(game.state() == GameState::Transition && game.inventory().coins == 10);
        saved = SaveSystem::load(save);
        assert(saved && saved->level == 2 && saved->coins == 10);
        game.update(0, {{}, true});
        assert(game.enemies().size() == 1 && game.enemies()[0].isBoss());
        walk(20, 0);
        assert(game.state() == GameState::Victory && game.inventory().coins == 11);
        game.update(0, {{}, true});
        assert(game.state() == GameState::Title);
        game.update(0, {{}, true});
        checkReset();
        assert(map.cell(2, 2) == 'S');
    }
    std::cout << "OK campaña de tres niveles, guardado, continuación, reinicio y victoria a 30/60/144 FPS\n";
}

