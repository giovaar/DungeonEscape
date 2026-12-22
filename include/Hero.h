#pragma once
#include <array>
#include <cstdint>

enum class Hero { Errante, Picara, Caballero, Mago };

struct HeroStats {
    const char* name;
    int price, hearts;
    float speed, dash, block;
    int swordDamage;
};

inline constexpr std::array<HeroStats, 4> heroes{{
    {"Errante",    0, 3, 1.00f, 30, 25, 1},
    {"Picara",    25, 2, 1.20f, 20, 25, 1},
    {"Caballero", 50, 4, 0.90f, 30, 15, 2},
    {"Mago",      80, 2, 1.00f, 30, 25, 0}
}};

struct Sanctuary {
    std::int64_t bankCoins = 0;
    unsigned unlocked = 1;
    Hero selected = Hero::Errante;

    bool owns(Hero hero) const {
        return unsigned(hero) < heroes.size() && (unlocked & (1u << unsigned(hero)));
    }
    bool equip(Hero hero) {
        if (unsigned(hero) >= heroes.size()) return false;
        const int cost = owns(hero) ? 0 : heroes[unsigned(hero)].price;
        if (bankCoins < cost) return false;
        bankCoins -= cost;
        unlocked |= 1u << unsigned(hero);
        selected = hero;
        return true;
    }
};
