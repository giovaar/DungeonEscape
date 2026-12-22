#pragma once
#include "GameMap.h"
#include "Player.h"
#include "Enemy.h"
#include "SaveSystem.h"
#include <string>
#include <vector>

enum class GameState { Title, Shrine, Playing, Transition, Victory, GameOver };

struct FloatingText {
    Vector2 position{};
    std::string message;
    float age = 0;
    float lifetime = 0.9f;
    Color tint{};
};

struct Input {
    Vector2 direction{};
    bool enter = false, restart = false, toggleFPS = false, attack = false, resume = false;
    bool dash = false, block = false;
    bool shrine = false;
    int select = 0;
};

class Game {
public:
    Game();
    explicit Game(const std::string& path, const std::string& save = "");
    const Sanctuary& sanctuary() const { return progress.profile; }
    const Player& hero() const { return player; }
    const std::vector<Enemy>& enemies() const { return patrols; }
    const std::vector<Projectile>& projectiles() const { return shots; }
    int run(bool smokeTest);
    void update(float dt, Input input);
    GameState state() const { return screen; }
    Vector2 position() const { return player.position(); }
    const Inventory& inventory() const { return player.inventory(); }
    const GameMap& level() const { return map; }
    bool needsKey() const { return player.needsKey(); }
    const std::vector<FloatingText>& texts() const { return floating; }
    float shake() const { return trauma; }
private:
    std::vector<Projectile> shots;
    void updateShots(float dt);
    void defend(Vector2 source, int damage, Enemy* attacker);
    void resetLevel();
    void openChest();
    void addText(Vector2 position, const std::string& message, Color tint);
    int currentLevelIndex = 0, startingCoins = 0;
    std::string firstMap, savePath;
    bool procedural = false, campaign, saveFailed = false;
    Checkpoint progress{0, 0, {}, false};
    int cursor = 0;
    bool persist(const Checkpoint& next);
    void cast();
    void startLevel(int index, int coins);
    GameMap map;
    std::vector<Enemy> patrols;
    Player player{map.spawn()};
    GameState screen = GameState::Title;
    struct Spark { Vector2 position; Color tint; float age = 0; };
    std::vector<Spark> sparks;
    std::vector<FloatingText> floating;
    float trauma = 0;
    bool showFPS = false;
    void draw() const;
};
