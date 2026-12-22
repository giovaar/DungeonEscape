#pragma once
#include <raylib.h>
#include "WorldObject.h"
#include <string>
#include <vector>

class GameMap {
public:
    explicit GameMap(const std::string& path);
    explicit GameMap(std::vector<std::string> grid);
    int width() const { return static_cast<int>(rows.front().size()); }
    int height() const { return static_cast<int>(rows.size()); }
    Vector2 spawn() const { return start; }
    char cell(int x, int y) const;
    bool blocked(Rectangle box) const;
    const std::vector<Vector2>& enemySpawns() const { return spawns; }
    const std::vector<Vector2>& bossSpawns() const { return bosses; }
    const std::vector<Vector2>& shadowSpawns() const { return shadows; }
    const std::vector<Vector2>& cultistSpawns() const { return cultists; }
    bool onSpikes(Vector2 center) const;
    bool atExit(Vector2 center) const;
    const std::vector<WorldObject>& objects() const { return items; }
    void resetObjects();
    Contact tryEnter(Rectangle box, Inventory& inventory);
private:
    bool hitsWall(Rectangle box) const;
    std::vector<WorldObject> items;
    std::vector<std::string> rows;
    std::vector<Vector2> spawns, bosses, shadows, cultists;
    Vector2 start{};
};
