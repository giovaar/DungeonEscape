#include "Game.h"
#include <cmath>

namespace {
constexpr const char* levels[] = {"maps/level1.txt", "maps/level2.txt", "maps/level3.txt"};
}

Game::Game(const std::string& path, const std::string& save)
    : firstMap(path), savePath(save), campaign(path == levels[0]),
      checkpoint(campaign ? SaveSystem::load(save) : std::nullopt), map(path) {
    resetLevel();
}

void Game::startLevel(int index, int coins) {
    map = GameMap(index == 0 ? firstMap : levels[index]);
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
    // Simular ambos movimientos juntos para detectar contactos incluso en cuadros largos.
    const int steps = static_cast<int>(std::ceil(dt * 60));
    const float step = dt / steps;
    for (int i = 0; i < steps && screen == GameState::Playing; ++i) {
        player.move(input.direction, step, map);
        if (i == 0 && input.attack) player.attack();
        if (map.onSpikes(player.position())) player.TakeDamage(1);
        for (auto& enemy : patrols) {
            enemy.update(step, map, player.position());
            enemy.receiveSwing(player);
            if (enemy.touches(player.hitbox())) player.TakeDamage(1);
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
}
