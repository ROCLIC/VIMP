// ROCLIC
#pragma once
#include "adapters/interface/game_adapter.hpp"
#include <filesystem>
#include <map>

namespace vimp {
using PersistentEntities = std::map<std::uint32_t, EntityId>;
// ROCLIC
// At shutdown, save the explicitly selected IDs. At startup, restore into fresh network slots.
void save_checkpoint(const std::filesystem::path &path, const IGameAdapter &world,
                     const PersistentEntities &selected);
PersistentEntities restore_checkpoint(const std::filesystem::path &path, IStatefulGameAdapter &world);
} // namespace vimp
// ROCLIC
