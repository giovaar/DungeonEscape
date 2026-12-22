#include "Enemy.h"
#include "GameMap.h"
#include <cmath>
#include "Player.h"
#include <algorithm>

void Enemy::receiveSwing(const Player& player) {
    if (!player.attacking() || lastSwing == player.swingId() || !touches(player.sword())) return;
    lastSwing = player.swingId();
    damage(player.stats().swordDamage);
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

std::optional<Projectile> Enemy::update(float dt, const GameMap& map, Vector2 target, bool aggro) {
    if (dt <= 0 || !alive()) return {};
    flash = std::max(0.f, flash - dt);
    if (stunTimer > 0) {
        stunTimer -= dt;
        return {}; // Aturdido: no se mueve ni ataca.
    }
    const float dx = target.x - center.x, dy = target.y - center.y;
    const float range = std::hypot(dx, dy);
    const bool shadow = kind == EnemyType::Shadow;
    const bool caster = kind == EnemyType::Cultist;
    const Vector2 aim = range > 0 ? Vector2{dx/range, dy/range} : Vector2{};
    auto visible = [&]() {
        if (range > (caster ? 360 : shadow ? 260 : 150)) return false;
        for (float d = 4; d < range; d += 4)
            if (map.blocked({center.x + aim.x*d - 1, center.y + aim.y*d - 1, 2, 2}))
                return false;
        return true;
    };
    if (caster) {
        remaining -= dt;
        if (remaining <= 0 && phase == Pattern::Warning) {
            phase = Pattern::Patrol;
            remaining = 1.4f;
            return Projectile{center, {charge.x * 220, charge.y * 220}};
        }
        if (remaining <= 0 && range > 0 && visible()) {
            phase = Pattern::Warning;
            remaining = 0.45f;
            charge = aim;
        }
        return {};
    }
    if (!isBoss() && aggro && target.x > 0 && target.y > 0 && visible()) {
        const float travel = std::min(range, dt * (shadow ? 155.f : 98.f));
        for (float d = 0; d < travel; d += 2) {
            const float step = std::min(2.f, travel - d);
            const auto before = center;
            center.x += aim.x * step;
            if (map.blocked(hitbox())) center.x = before.x;
            center.y += aim.y * step;
            if (map.blocked(hitbox())) center.y = before.y;
        }
        return {};
    }
    if (shadow) return {};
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
        if (phase == Pattern::Warning) return {};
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
    return {};
}
