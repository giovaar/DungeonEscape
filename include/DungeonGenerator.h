#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace DungeonGenerator {
std::vector<std::string> generate(int floorNumber, std::uint32_t seed);
}
