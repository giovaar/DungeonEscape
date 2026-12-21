#pragma once
#include <raylib.h>
#include "WorldObject.h"
class GameMap;

enum class Facing { Up, Down, Left, Right };

class Player {
public:
    static constexpr int maxHealth = 3;
    int health() const { return life; }
    bool invulnerable() const { return invulnerabilityTimer > 0; }
    bool IsDead() const { return life == 0; }
    void TakeDamage(int amount);
    explicit Player(Vector2 spawn, int coins = 0) : bag{0, coins}, center(spawn) {}
    Vector2 position() const { return center; }
    Rectangle hitbox() const;
    Facing facing() const { return heading; }
    bool attacking() const { return active > 0; }
    unsigned long long swingId() const { return swing; }
    void attack();
    Rectangle sword() const;
    void move(Vector2 direction, float dt, GameMap& map);
    const Inventory& inventory() const { return bag; }
    bool needsKey() const { return notice > 0; }
private:
    Facing heading = Facing::Down;
    float active = 0, cooldown = 0;
    unsigned long long swing = 0;
    int life = maxHealth;
    double invulnerabilityTimer = 0;
    Inventory bag{};
    float notice = 0;
    Vector2 center;
};
