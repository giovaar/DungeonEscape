#include "Game.h"
#include "Constants.h"
#include <algorithm>
#include <cmath>
#include <random>
#include "DungeonGenerator.h"

namespace {
constexpr const char* levels[] = {"maps/level1.txt", "maps/level2.txt", "maps/level3.txt"};

Vector2 normalized(Vector2 from, Vector2 toward) {
    const float dx = from.x - toward.x, dy = from.y - toward.y;
    const float length = std::hypot(dx, dy);
    return length > 0 ? Vector2{dx / length, dy / length} : Vector2{0, -1};
}
}

Game::Game() : Game(levels[0]) { procedural = true; }

Game::Game(const std::string& path, const std::string& save)
    : firstMap(path), savePath(save), campaign(path == levels[0]),
      checkpoint(campaign ? SaveSystem::load(save) : std::nullopt), map(path) {
    resetLevel();
}

void Game::startLevel(int index, int coins) {
    if (procedural) {
        static std::mt19937 seeds(std::random_device{}());
        map = GameMap(DungeonGenerator::generate(index + 1, seeds()));
    } else map = GameMap(index == 0 ? firstMap : levels[index]);
    currentLevelIndex = index;
    startingCoins = coins;
    screen = GameState::Playing;
    resetLevel();
}

void Game::resetLevel() {
    map.resetObjects();
    player = Player(map.spawn(), startingCoins);
    patrols.clear();
    for (const auto spawn : map.enemySpawns()) patrols.emplace_back(spawn);
    for (const auto spawn : map.bossSpawns()) patrols.emplace_back(spawn, true);
    floating.clear();
    trauma = 0;
}

void Game::addText(Vector2 position, const std::string& message, Color tint) {
    floating.push_back({position, message, 0, 0.9f, tint});
}

void Game::openChest() {
    constexpr int base = 3;
    if (player.health() < Player::maxHealth) {
        player.heal(1);
        player.gainCoins(base);
        addText({player.position().x, player.position().y - 12}, "+1 Corazon", cfg::crimson);
        addText({player.position().x, player.position().y + 10}, "+3 Monedas", cfg::gold);
    } else {
        player.gainCoins(base + 3);
        addText(player.position(), "+6 Monedas", cfg::gold);
    }
}

void Game::update(float dt, Input input) {
    if (input.toggleFPS) showFPS = !showFPS;
    if (screen == GameState::Title) {
        if (input.enter) startLevel(0, 0);
        else if (input.resume && checkpoint) startLevel(checkpoint->level, checkpoint->coins);
        return;
    }
    if (screen == GameState::Transition) {
        if (input.enter) startLevel(currentLevelIndex + 1, inventory().coins);
        return;
    }
    if (input.restart && (screen == GameState::GameOver || screen == GameState::Playing)) {
        resetLevel();
        screen = GameState::Playing;
        return;
    }
    if (screen != GameState::Playing) {
        if (input.enter) {
            resetLevel();
            screen = GameState::Title;
        }
        return;
    }
    if (dt <= 0) return;

    player.setBlocking(input.block);
    trauma = std::max(0.f, trauma - dt * 40);

    // Simular ambos movimientos juntos para detectar contactos incluso en cuadros largos.
    const int steps = static_cast<int>(std::ceil(dt * 60));
    const float step = dt / steps;
    for (int i = 0; i < steps && screen == GameState::Playing; ++i) {
        player.move(input.direction, step, map);
        if (i == 0) {
            if (input.attack) player.attack();
            if (input.dash) player.tryDash(input.direction);
        }
        if (map.onSpikes(player.position())) player.TakeDamage(1);
        for (auto& enemy : patrols) {
            const int hpBefore = enemy.hp();
            enemy.update(step, map, player.position());
            enemy.receiveSwing(player);
            if (enemy.hp() < hpBefore) {
                enemy.knockback(normalized(enemy.position(), player.position()), map);
                trauma = std::max(trauma, 3.f);
            }
            if (enemy.touches(player.hitbox())) {
                switch (player.guard(1)) {
                    case GuardResult::Parry:
                        enemy.stun(0.8f);
                        enemy.knockback(normalized(enemy.position(), player.position()), map);
                        addText({player.position().x, player.position().y - 18}, "PARRY!", cfg::ivory);
                        trauma = std::max(trauma, 5.f);
                        break;
                    case GuardResult::Blocked:
                        addText({player.position().x, player.position().y - 18}, "BLOQUEADO", cfg::steel);
                        trauma = std::max(trauma, 2.f);
                        break;
                    case GuardResult::Guarded:
                        break;
                    case GuardResult::Hit: {
                        const int before = player.health();
                        player.TakeDamage(1);
                        if (player.health() < before) {
                            player.knockback(normalized(player.position(), enemy.position()), map);
                            trauma = std::max(trauma, 4.f);
                        }
                        break;
                    }
                }
            }
        }
        if (player.contact() == Contact::Chest) {
            openChest();
            player.clearContact();
        }
        if (player.IsDead()) screen = GameState::GameOver;
        else if (map.atExit(player.position())) {
            if (campaign && currentLevelIndex < 2) {
                Checkpoint next{currentLevelIndex + 1, inventory().coins};
                saveFailed = !SaveSystem::save(savePath, next);
                if (!saveFailed) checkpoint = next;
                screen = GameState::Transition;
            } else screen = GameState::Victory;
        }
    }
    for (auto& text : floating) text.age += dt;
    floating.erase(std::remove_if(floating.begin(), floating.end(),
        [](const FloatingText& text) { return text.age >= text.lifetime; }), floating.end());
}
