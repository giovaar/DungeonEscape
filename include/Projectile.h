#pragma once
#include <raylib.h>

struct Projectile {
    Vector2 position, velocity;
    float radius = 5;
    int damage = 1;
    bool hostile = true;
    float lifetime = 3;

    Rectangle hitbox() const {
        return {position.x-radius, position.y-radius, 2*radius, 2*radius};
    }
};
