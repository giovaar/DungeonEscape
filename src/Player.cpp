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

Rectangle Player::hitbox() const {
    return {center.x - 10, center.y - 9, 20, 18};
}

void Player::attack() {
    if (cooldown > 0 || IsDead()) return;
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

void Player::move(Vector2 direction, float dt, GameMap& map) {
    if (dt <= 0 || IsDead()) return;
    // Los temporizadores avanzan también si el jugador está quieto.
    invulnerabilityTimer = std::max(0.0, invulnerabilityTimer - dt);
    active = std::max(0.f, active - dt);
    cooldown = std::max(0.f, cooldown - dt);
    notice -= dt;
    const auto canEnter = [&]() {
        const Contact result = map.tryEnter(hitbox(), bag);
        if (result == Contact::NeedsKey) notice = 1.2f;
        if (result == Contact::Unlocked || bag.keys > 0) notice = 0;
        return result == Contact::Free || result == Contact::Unlocked;
    };
    const float length = std::hypot(direction.x, direction.y);
    if (length == 0) return;
    if (std::abs(direction.x) >= std::abs(direction.y))
        heading = direction.x > 0 ? Facing::Right : Facing::Left;
    else
        heading = direction.y > 0 ? Facing::Down : Facing::Up;
    // Subpasos cortos evitan atravesar paredes si cae la tasa de cuadros.
    const int steps = static_cast<int>(std::ceil(dt * cfg::speed / 2));
    const float step = dt * cfg::speed / (length * steps);
    for (int i = 0; i < steps; ++i) {
        const Vector2 previous = center;
        center.x += direction.x * step;
        if (!canEnter()) center.x = previous.x;
        center.y += direction.y * step;
        if (!canEnter()) center.y = previous.y;
    }
}
