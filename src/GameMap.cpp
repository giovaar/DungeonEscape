#include "GameMap.h"
#include "Constants.h"
#include <cmath>
#include <fstream>
#include <stdexcept>

static std::vector<std::string> readRows(const std::string& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("No se pudo abrir " + path);
    std::vector<std::string> grid;
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        grid.push_back(line);
    }
    if (input.bad()) throw std::runtime_error("Error leyendo " + path);
    return grid;
}

GameMap::GameMap(const std::string& path) : GameMap(readRows(path)) {}

GameMap::GameMap(std::vector<std::string> grid) {
    int starts = 0, exits = 0;
    for (auto& line : grid) {
        const int y = height();
        if (line.empty() || (y && line.size() != rows.front().size()))
            throw std::runtime_error("Ancho incorrecto en fila " + std::to_string(y + 1));
        if (line.find_first_not_of("#.SETKCDM^XBFA") != std::string::npos)
            throw std::runtime_error("Simbolo desconocido en fila " + std::to_string(y + 1));
        for (int x = 0; x < static_cast<int>(line.size()); ++x) {
            if (line[x] == 'X' || line[x] == 'B' || line[x] == 'F' || line[x] == 'A') {
                auto& group = line[x] == 'B' ? bosses : line[x] == 'F' ? shadows :
                              line[x] == 'A' ? cultists : spawns;
                group.push_back({(x + 0.5f) * cfg::tile, (y + 0.5f) * cfg::tile});
                line[x] = '.';
            }
            if (line[x] == 'S') {
                ++starts;
                start = {(x + 0.5f) * cfg::tile, (y + 0.5f) * cfg::tile};
            }
            if (line[x] == 'E') ++exits;
            if (line[x] == 'K' || line[x] == 'C' || line[x] == 'D' || line[x] == 'M') {
                items.push_back({static_cast<ObjectType>(line[x]), x, y});
                line[x] = '.';
            }
        }
        rows.push_back(line);
    }
    if (starts != 1 || exits != 1)
        throw std::runtime_error("El mapa requiere un inicio S y una salida E");
}

char GameMap::cell(int x, int y) const {
    if (x < 0 || y < 0 || x >= width() || y >= height()) return '#';
    return rows[y][x];
}

static int indexOf(float coordinate) {
    return static_cast<int>(std::floor(coordinate / cfg::tile));
}

bool GameMap::hitsWall(Rectangle box) const {
    // El borde derecho e inferior se pueden apoyar en la pared.
    for (int y = indexOf(box.y); y < (box.y + box.height) / cfg::tile; ++y) {
        for (int x = indexOf(box.x); x < (box.x + box.width) / cfg::tile; ++x) {
            const char c = cell(x, y);
            if (c == '#' || c == 'T') return true;
        }
    }
    return false;
}

static bool touches(Rectangle box, const WorldObject& item) {
    const int x = item.x * cfg::tile, y = item.y * cfg::tile;
    return box.x < x + cfg::tile && box.x + box.width > x &&
           box.y < y + cfg::tile && box.y + box.height > y;
}

bool GameMap::blocked(Rectangle box) const {
    if (hitsWall(box)) return true;
    for (const auto& item : items)
        if (item.locked() && touches(box, item)) return true;
    return false;
}

Contact GameMap::tryEnter(Rectangle box, Inventory& inventory) {
    // Validar el paso completo antes de consumir llaves o entregar recompensas.
    if (hitsWall(box)) return Contact::Wall;
    int required = 0;
    for (const auto& item : items)
        if (item.locked() && touches(box, item)) ++required;
    if (required > inventory.keys) return Contact::NeedsKey;

    bool openedChest = false;
    for (auto& item : items) {
        if (item.used || !touches(box, item)) continue;
        switch (item.type) {
            case ObjectType::Door:  --inventory.keys; break;
            case ObjectType::Key:   ++inventory.keys; break;
            case ObjectType::Coin:  ++inventory.coins; break;
            case ObjectType::Chest: break; // La recompensa depende de la salud: la aplica Game.
        }
        item.used = true;
        if (item.type == ObjectType::Chest) openedChest = true;
    }
    if (openedChest) return Contact::Chest;
    return required ? Contact::Unlocked : Contact::Free;
}

void GameMap::resetObjects() {
    for (auto& item : items) item.used = false;
}

bool GameMap::onSpikes(Vector2 center) const {
    return cell(indexOf(center.x), indexOf(center.y)) == '^';
}

bool GameMap::atExit(Vector2 center) const {
    return cell(indexOf(center.x), indexOf(center.y)) == 'E';
}
