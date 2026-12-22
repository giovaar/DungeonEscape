#pragma once
#include <raylib.h>
#include "WorldObject.h"
#include "Hero.h"
class GameMap;

enum class Facing { Up, Down, Left, Right };

// Resultado de resolver un impacto de contacto contra el jugador.
enum class GuardResult { Hit, Blocked, Parry, Guarded };

class Player {
public:
    static constexpr int maxHealth = 3;

    // Stamina y combate con peso (v0.2).
    static constexpr float maxStamina = 100.0f;
    static constexpr float dashCost = 30.0f;
    static constexpr float blockCost = 25.0f;
    static constexpr float parryWindow = 0.20f;
    static constexpr float dashTime = 0.18f;
    static constexpr float dashCooldownTime = 0.40f;
    static constexpr float dashSpeed = 520.0f;
    static constexpr float blockSpeedFactor = 0.5f;
    static constexpr float regenRate = 28.0f;
    static constexpr float guardRecovery = 0.30f;

    int health() const { return life; }
    float stamina() const { return energy; }
    float staminaFraction() const { return energy / maxStamina; }
    bool invulnerable() const { return invulnerabilityTimer > 0 || dashTimer > 0; }
    bool IsDead() const { return life == 0; }
    void TakeDamage(int amount);
    explicit Player(Vector2 spawn, int coins = 0, Hero hero = Hero::Errante)
        : identity(hero), life(stats().hearts), bag{0, coins}, center(spawn) {}
    Hero heroType() const { return identity; }
    const HeroStats& stats() const { return heroes[unsigned(identity)]; }
    Vector2 position() const { return center; }
    Rectangle hitbox() const;
    Facing facing() const { return heading; }
    bool attacking() const { return active > 0 && stats().swordDamage > 0; }
    unsigned long long swingId() const { return swing; }
    void attack();
    Rectangle sword() const;
    void move(Vector2 direction, float dt, GameMap& map);

    // v0.2: stamina, dash y escudo.
    bool isDashing() const { return dashTimer > 0; }
    bool blocking() const { return shield; }
    bool tryDash(Vector2 direction);
    void setBlocking(bool held);
    GuardResult guard(int amount);
    void knockback(Vector2 direction, GameMap& map);
    void heal(int amount);
    void gainCoins(int amount);
    Contact contact() const { return lastContact; }
    void clearContact() { lastContact = Contact::Free; }

    const Inventory& inventory() const { return bag; }
    bool needsKey() const { return notice > 0; }
private:
    Facing heading = Facing::Down;
    float active = 0, cooldown = 0;
    unsigned long long swing = 0;
    Hero identity;
    int life;
    double invulnerabilityTimer = 0;
    Inventory bag{};
    float notice = 0;
    Vector2 center;

    float energy = maxStamina;
    float dashTimer = 0, dashCooldown = 0;
    Vector2 dashDir{};
    bool shield = false;
    float blockTimer = 0, guardTimer = 0;
    Contact lastContact = Contact::Free;
};
