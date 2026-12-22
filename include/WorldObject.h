#pragma once

enum class ObjectType : char { Key = 'K', Coin = 'M', Chest = 'C', Door = 'D' };

struct WorldObject {
    ObjectType type;
    int x, y; // Coordenadas de celda.
    bool used = false; // Recogido para objetos, abierto para cofres y puertas.

    bool locked() const { return type == ObjectType::Door && !used; }
};

struct Inventory {
    int keys = 0;
    int coins = 0;
};

enum class Contact { Free, Wall, NeedsKey, Unlocked, Chest };
