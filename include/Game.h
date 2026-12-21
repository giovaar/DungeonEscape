#pragma once
#include "GameMap.h"
#include "Player.h"
#include "Enemy.h"
#include "SaveSystem.h"

enum class GameState { Title, Playing, Transition, Victory, GameOver };

struct Input {
    Vector2 direction{};
    bool enter = false, restart = false, toggleFPS = false, attack = false, resume = false;
};

class Game {
public:
    explicit Game(const std::string& path = "maps/level1.txt", const std::string& save = "savegame.txt");
    const Player& hero() const { return player; }
    const std::vector<Enemy>& enemies() const { return patrols; }
    int run(bool smokeTest);
    void update(float dt, Input input);
    GameState state() const { return screen; }
    Vector2 position() const { return player.position(); }
    const Inventory& inventory() const { return player.inventory(); }
    const GameMap& level() const { return map; }
    bool needsKey() const { return player.needsKey(); }
private:
    void resetLevel();
    int currentLevelIndex = 0, startingCoins = 0;
    std::string firstMap, savePath;
    bool campaign, saveFailed = false;
    std::optional<Checkpoint> checkpoint;
    void startLevel(int index, int coins);
    GameMap map;
    std::vector<Enemy> patrols;
    Player player{map.spawn()};
    GameState screen = GameState::Title;
    struct Spark { Vector2 position; Color tint; float age = 0; };
    std::vector<Spark> sparks;
    bool showFPS = false;
    void draw() const;
};
