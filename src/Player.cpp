#include "Player.h"
#include "GameMap.h"
#include "Constants.h"
#include <cmath>
#include <algorithm>

void Player::TakeDamage(int amount) {
    if (amount <= 0 || IsDead() || invulnerable()) return;
    life = std::max(0, life - amount);
    invulnerabilityTimer = 1.2;
}

void Player::heal(int amount) {
    if (amount <= 0) return;
    life = std::min(stats().hearts, life + amount);
}

void Player::gainCoins(int amount) {
    bag.coins += amount;
}

Rectangle Player::hitbox() const {
    return {center.x - 10, center.y - 9, 20, 18};
}

void Player::attack() {
    if (cooldown > 0 || IsDead() || shield) return;
    ++swing;
    active = 0.18f;
    cooldown = 0.35f;
}

Rectangle Player::sword() const {
    if (!attacking()) return {};
    switch (heading) {
        case Facing::Right: return {center.x + 10, center.y - 11, 25, 22};
        case Facing::Left: return {center.x - 35, center.y - 11, 25, 22};
        case Facing::Up: return {center.x - 11, center.y - 34, 22, 25};
        case Facing::Down: return {center.x - 11, center.y + 9, 22, 25};
    }
    return {};
}

static Vector2 facingVector(Facing heading) {
    switch (heading) {
        case Facing::Up: return {0, -1};
        case Facing::Down: return {0, 1};
        case Facing::Left: return {-1, 0};
        default: return {1, 0};
    }
}

bool Player::tryDash(Vector2 direction) {
    if (IsDead() || dashCooldown > 0 || energy < stats().dash) return false;
    Vector2 dir = direction;
    if (std::hypot(dir.x, dir.y) < 0.0001f) dir = facingVector(heading);
    const float length = std::hypot(dir.x, dir.y);
    dashDir = {dir.x / length, dir.y / length};
    if (std::abs(dashDir.x) >= std::abs(dashDir.y))
        heading = dashDir.x > 0 ? Facing::Right : Facing::Left;
    else
        heading = dashDir.y > 0 ? Facing::Down : Facing::Up;
    dashTimer = dashTime;
    dashCooldown = dashCooldownTime;
    energy -= stats().dash;
    shield = false;
    blockTimer = 0;
    return true;
}

void Player::setBlocking(bool held) {
    shield = held && !IsDead();
    if (!shield) blockTimer = 0;
}

GuardResult Player::guard(int amount) {
    if (amount <= 0 || IsDead()) return GuardResult::Guarded;
    if (guardTimer > 0) return GuardResult::Guarded;
    if (shield && energy >= stats().block) {
        energy -= stats().block;
        guardTimer = guardRecovery;
        return blockTimer < parryWindow ? GuardResult::Parry : GuardResult::Blocked;
    }
    return GuardResult::Hit;
}

void Player::knockback(Vector2 direction, GameMap& map) {
    const float distance = 10.0f;
    const int steps = 4;
    for (int i = 0; i < steps; ++i) {
        const Vector2 previous = center;
        center.x += direction.x * distance / steps;
        if (map.blocked(hitbox())) center.x = previous.x;
        center.y += direction.y * distance / steps;
        if (map.blocked(hitbox())) center.y = previous.y;
    }
}

void Player::move(Vector2 direction, float dt, GameMap& map) {
    if (dt <= 0 || IsDead()) return;
    // El estado de dash al inicio del paso decide regeneración y velocidad.
    const bool dashing = dashTimer > 0;
    invulnerabilityTimer = std::max(0.0, invulnerabilityTimer - dt);
    guardTimer = std::max(0.f, guardTimer - dt);
    dashCooldown = std::max(0.f, dashCooldown - dt);
    dashTimer = std::max(0.f, dashTimer - dt);
    active = std::max(0.f, active - dt);
    cooldown = std::max(0.f, cooldown - dt);
    notice -= dt;

    // La stamina se regenera solo cuando no se bloquea ni se esquiva.
    if (!shield && !dashing)
        energy = std::min(maxStamina, energy + regenRate * dt);

    if (shield) blockTimer += dt; else blockTimer = 0;

    const auto canEnter = [&]() {
        const Contact result = map.tryEnter(hitbox(), bag);
        if (result == Contact::NeedsKey) notice = 1.2f;
        if (result == Contact::Unlocked || bag.keys > 0) notice = 0;
        if (result == Contact::Chest) lastContact = Contact::Chest;
        return result == Contact::Free || result == Contact::Unlocked || result == Contact::Chest;
    };

    Vector2 velocity{};
    if (dashing) {
        velocity = {dashDir.x * dashSpeed, dashDir.y * dashSpeed};
    } else {
        const float length = std::hypot(direction.x, direction.y);
        if (length == 0) return;
        if (std::abs(direction.x) >= std::abs(direction.y))
            heading = direction.x > 0 ? Facing::Right : Facing::Left;
        else
            heading = direction.y > 0 ? Facing::Down : Facing::Up;
        const float multiplier = stats().speed * (shield ? blockSpeedFactor : 1.f);
        velocity = {direction.x / length * cfg::speed * multiplier,
                    direction.y / length * cfg::speed * multiplier};
    }

    // Subpasos cortos evitan atravesar paredes si cae la tasa de cuadros.
    const float speed = std::hypot(velocity.x, velocity.y);
    const int steps = std::max(1, static_cast<int>(std::ceil(speed * dt / 2)));
    const float step = dt / steps;
    for (int i = 0; i < steps; ++i) {
        const Vector2 previous = center;
        center.x += velocity.x * step;
        if (!canEnter()) center.x = previous.x;
        center.y += velocity.y * step;
        if (!canEnter()) center.y = previous.y;
    }
}
