#pragma once
#include <raylib.h>
#include <algorithm>
class GameMap;

class Player;
enum class Pattern { Patrol, Warning, Charge };

class Enemy {
public:
    explicit Enemy(Vector2 spawn, bool boss = false) : center(spawn), maximum(boss ? 8 : 2), life(maximum) {}
    bool isBoss() const { return maximum == 8; }
    bool alive() const { return life > 0; }
    int hp() const { return life; }
    int maxHp() const { return maximum; }
    bool flashing() const { return flash > 0; }
    bool stunned() const { return stunTimer > 0; }
    Pattern pattern() const { return phase; }
    void receiveSwing(const Player& player);
    Vector2 position() const { return center; }
    Rectangle hitbox() const;
    void update(float dt, const GameMap& map, Vector2 target = {});
    bool touches(Rectangle target) const;
    void stun(float duration) { stunTimer = std::max(stunTimer, duration); }
    void knockback(Vector2 direction, const GameMap& map);
private:
    Vector2 center;
    int maximum, life;
    float flash = 0, remaining = 1.4f;
    Pattern phase = Pattern::Patrol;
    Vector2 charge{};
    unsigned long long lastSwing = 0;
    int direction = 1;
    float stunTimer = 0;
};
