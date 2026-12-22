#include "DungeonGenerator.h"
#include <algorithm>
#include <random>
#include <stdexcept>

namespace {
struct Point { int x, y; };
}

std::vector<std::string> DungeonGenerator::generate(int floorNumber, std::uint32_t seed) {
    if (floorNumber < 1) throw std::invalid_argument("Piso invalido");
    std::mt19937 rng(seed);
    auto pick = [&](int n) { return std::uniform_int_distribution<int>(0, n - 1)(rng); };
    const int goal = 3 + pick(3);
    const int branch = 1 + pick(goal - 2);
    const int keyRoom = 1 + pick(goal - 1);
    // Ruta monótona. Cada paso aumenta la distancia al inicio en una sala.
    constexpr int step = 16;
    std::vector<Point> rooms{{0, 0}};
    for (int i = 1; i <= goal; ++i) {
        Point p = rooms.back();
        if (pick(2)) p.x += step;
        else p.y += step;
        rooms.push_back(p);
    }
    // El tesoro queda en el eje perpendicular al tramo de entrada, hacia atrás.
    Point treasure = rooms[branch];
    if (treasure.x == rooms[branch - 1].x) treasure.x -= step;
    else treasure.y -= step;
    rooms.push_back(treasure);
    int minX = 0, minY = 0;
    for (auto p : rooms) {
        minX = std::min(minX, p.x);
        minY = std::min(minY, p.y);
    }
    for (auto& p : rooms) {
        p.x += 7 - minX;
        p.y += 7 - minY;
    }
    std::vector<std::string> grid(rooms[goal].y + 8, std::string(rooms[goal].x + 8, '#'));
    auto carve = [&](int left, int top, int right, int bottom) {
        for (int y = top; y <= bottom; ++y)
            for (int x = left; x <= right; ++x) grid[y][x] = '.';
    };
    for (int i = 1; i <= goal + 1; ++i) {
        auto a = rooms[i == goal + 1 ? branch : i - 1], b = rooms[i];
        carve(std::min(a.x,b.x), std::min(a.y,b.y),
              std::max(a.x,b.x) + 1, std::max(a.y,b.y) + 1);
    }
    for (int i = 0; i <= goal + 1; ++i) {
        auto [x,y] = rooms[i];
        const int w = i == goal ? 6 : 4 + pick(2);
        const int h = i == goal ? 5 : 3 + pick(2);
        carve(x-w, y-h, x+w, y+h);
        grid[y-h-1][x-w+1] = grid[y-h-1][x+w-1] = 'T';
        if (i == 0) grid[y][x] = 'S';
        else if (i == goal) {
            // Nicho de salida con un único acceso, fuera del pasillo doble.
            grid[y][x+w] = 'E';
            if (floorNumber < 3) {
                grid[y-1][x+w] = grid[y+1][x+w] = '#';
                grid[y][x+w-1] = 'D';
            } else grid[y][x] = 'B';
        } else if (i > goal) {
            grid[y][x] = 'C';
            grid[y][x-2] = grid[y][x+2] = 'M';
        } else {
            grid[y-2][x+pick(5)-2] = 'X';
            grid[y+2][x+pick(5)-2] = '^';
            grid[y][x-2] = 'M';
            if (pick(100) < (floorNumber == 1 ? 35 : 70))
                grid[y+1][x+3] = pick(2) ? 'F' : 'A';
            if (i == keyRoom && floorNumber < 3) grid[y][x+2] = 'K';
        }
    }
    if (pick(2)) std::reverse(grid.begin(), grid.end());
    if (pick(2)) for (auto& row : grid) std::reverse(row.begin(), row.end());
    return grid;
}
