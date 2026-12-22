#pragma once
#include "Projectile.h"
#include <optional>
#include <algorithm>
class GameMap;

class Player;
enum class EnemyType { Guard, Shadow, Cultist, Boss };
enum class Pattern { Patrol, Warning, Charge };

class Enemy {
public:
    explicit Enemy(Vector2 spawn, bool boss = false) : Enemy(spawn, boss ? EnemyType::Boss : EnemyType::Guard) {}
    Enemy(Vector2 spawn, EnemyType type) : center(spawn), kind(type),
        maximum(type == EnemyType::Boss ? 8 : type == EnemyType::Shadow ? 1 : 2), life(maximum) {}
    EnemyType type() const { return kind; }
    bool isBoss() const { return kind == EnemyType::Boss; }
    bool alive() const { return life > 0; }
    int hp() const { return life; }
    int maxHp() const { return maximum; }
    bool flashing() const { return flash > 0; }
    bool stunned() const { return stunTimer > 0; }
    Pattern pattern() const { return phase; }
    void receiveSwing(const Player& player);
    Vector2 position() const { return center; }
    Rectangle hitbox() const;
    std::optional<Projectile> update(float dt, const GameMap& map, Vector2 target = {}, bool aggro = true);
    void damage(int amount) { life = std::max(0, life - amount); flash = 0.14f; }
    bool touches(Rectangle target) const;
    void stun(float duration) { stunTimer = std::max(stunTimer, duration); }
    void knockback(Vector2 direction, const GameMap& map);
private:
    Vector2 center;
    EnemyType kind;
    int maximum, life;
    float flash = 0, remaining = 1.4f;
    Pattern phase = Pattern::Patrol;
    Vector2 charge{};
    unsigned long long lastSwing = 0;
    int direction = 1;
    float stunTimer = 0;
};
