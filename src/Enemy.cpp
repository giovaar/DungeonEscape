#include "Enemy.h"
#include "GameMap.h"
#include <cmath>
#include "Player.h"
#include <algorithm>

void Enemy::receiveSwing(const Player& player) {
    if (!player.attacking() || lastSwing == player.swingId() || !touches(player.sword())) return;
    lastSwing = player.swingId();
    --life;
    flash = 0.14f;
}

Rectangle Enemy::hitbox() const {
    if (isBoss()) return {center.x - 17, center.y - 16, 34, 32};
    return {center.x - 12, center.y - 11, 24, 22};
}

bool Enemy::touches(Rectangle target) const {
    const auto box = hitbox();
    return alive() && box.x < target.x + target.width && target.x < box.x + box.width &&
           box.y < target.y + target.height && target.y < box.y + box.height;
}

void Enemy::knockback(Vector2 direction, const GameMap& map) {
    const float distance = 12.0f;
    const int steps = 4;
    for (int i = 0; i < steps; ++i) {
        const Vector2 previous = center;
        center.x += direction.x * distance / steps;
        if (map.blocked(hitbox())) center.x = previous.x;
        center.y += direction.y * distance / steps;
        if (map.blocked(hitbox())) center.y = previous.y;
    }
}

void Enemy::update(float dt, const GameMap& map, Vector2 target) {
    if (dt <= 0 || !alive()) return;
    flash = std::max(0.f, flash - dt);
    if (stunTimer > 0) {
        stunTimer -= dt;
        return; // Aturdido: no se mueve ni ataca.
    }
    if (isBoss()) {
        remaining -= dt;
        if (remaining <= 0) {
            if (phase == Pattern::Patrol) {
                phase = Pattern::Warning;
                remaining = 0.55f;
                const float dx = target.x - center.x, dy = target.y - center.y;
                const float length = std::hypot(dx, dy);
                charge = length > 0 ? Vector2{dx / length, dy / length} : Vector2{float(direction), 0};
            } else if (phase == Pattern::Warning) {
                phase = Pattern::Charge;
                remaining = 0.32f;
            } else {
                phase = Pattern::Patrol;
                remaining = 1.4f;
            }
        }
        if (phase == Pattern::Warning) return;
    }
    const float speed = phase == Pattern::Charge ? 210 : isBoss() ? 34 : 72;
    const int steps = static_cast<int>(std::ceil(speed * dt / 2));
    const float distance = speed * dt / steps;
    // Consultar obstáculos sin activar objetos ni abrir puertas.
    for (int i = 0; i < steps; ++i) {
        const Vector2 previous = center;
        const Vector2 motion = phase == Pattern::Charge ? charge : Vector2{float(direction), 0};
        center.x += motion.x * distance;
        center.y += motion.y * distance;
        if (map.blocked(hitbox())) {
            center = previous;
            if (phase == Pattern::Charge) break;
            direction = -direction;
        }
    }
}
