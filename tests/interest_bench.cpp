// ROCLIC
#include "engine/synchronization/interest.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <utility>

namespace {
namespace p = vimp::protocol;
using Clock = std::chrono::steady_clock;
constexpr std::uint32_t radius = 12;
constexpr std::int64_t radiusMm = radius * 1000;
constexpr std::int64_t retentionMm = radiusMm + radiusMm / 8;
constexpr std::size_t observers = 500;
constexpr std::size_t repetitions = 9;

auto entity_id(const p::WorldEntity &entity) { return entity.position.id; }

struct Query {
    vimp::MotionPoint center;
    vimp::EntityId owned;
    std::vector<p::WorldEntity> previous;
};

struct Candidate {
    std::int64_t distance;
    const p::WorldEntity *entity;
};

std::vector<p::WorldEntity> scan(std::span<const p::WorldEntity> world, const Query &query) {
    std::vector<p::WorldEntity> selected;
    std::vector<Candidate> candidates;
    for (const auto &entity : world) {
        if (entity.position.id == query.owned) {
            selected.push_back(entity);
            continue;
        }
        const auto dx = std::int64_t{entity.position.xMm} - query.center.xMm;
        const auto dy = std::int64_t{entity.position.yMm} - query.center.yMm;
        const auto distance = dx * dx + dy * dy;
        if (distance <= radiusMm * radiusMm ||
            (distance <= retentionMm * retentionMm &&
             std::ranges::binary_search(query.previous, entity_id(entity), {}, entity_id)))
            candidates.push_back({distance, &entity});
    }

    const auto limit = std::min(p::max_world_entities - selected.size(), candidates.size());
    const auto end = candidates.begin() + static_cast<std::ptrdiff_t>(limit);
    std::partial_sort(candidates.begin(), end, candidates.end(), [](const auto &left, const auto &right) {
        return std::tie(left.distance, left.entity->position.id) <
               std::tie(right.distance, right.entity->position.id);
    });
    selected.reserve(selected.size() + limit);
    for (auto entry = candidates.begin(); entry != end; ++entry)
        selected.push_back(*entry->entity);
    std::ranges::sort(selected, {}, entity_id);
    return selected;
}

std::vector<p::WorldEntity> make_world(int width, std::int32_t spacing) {
    std::vector<p::WorldEntity> world;
    for (int row = 0; row < width; ++row) {
        for (int col = 0; col < width; ++col) {
            const auto kind = row % 2 ? vimp::EntityKind::Object : vimp::EntityKind::Vehicle;
            world.push_back({{world.size() + 1, (col - width / 2) * spacing,
                              (row - width / 2) * spacing, 0}, kind});
        }
    }
    return world;
}

std::vector<Query> make_queries(std::span<const p::WorldEntity> world) {
    std::vector<Query> queries;
    queries.reserve(observers);
    for (std::size_t index = 0; index < observers; ++index) {
        const auto &position = world[index * 37 % world.size()].position;
        const auto owned = index % 4 ? position.id : vimp::EntityId{};
        Query query{{position.xMm - 650, position.yMm + 1600, 0}, owned, {}};
        query.previous = scan(world, query);
        query.center.xMm += static_cast<std::int32_t>(index % 20) * 375;
        queries.push_back(std::move(query));
    }
    return queries;
}

// ROCLIC
template <class Select>
double measure_queries(std::span<const Query> queries, Select select) {
    std::uint64_t entityCount = 0;
    const auto started = Clock::now();
    for (const auto &query : queries)
        entityCount += select(query).size();
    const auto elapsed = Clock::now() - started;
    if (entityCount == 0)
        throw std::runtime_error("Interest benchmark selected no entities");
    return std::chrono::duration<double, std::nano>(elapsed).count() /
           static_cast<double>(queries.size());
}

void measure(std::string_view name, int width, std::int32_t spacing) {
    const auto world = make_world(width, spacing);
    const auto queries = make_queries(world);
    vimp::WorldInterest interest(radius);
    interest.rebuild(world);
    const auto indexed = [&](const Query &query) {
        return interest.select(world, query.center, query.owned, query.previous, p::max_world_entities);
    };
    const auto linear = [&](const Query &query) { return scan(world, query); };
    for (const auto &query : queries) {
        if (indexed(query) != linear(query))
            throw std::runtime_error("Indexed and linear query returned different views");
    }

    std::array<double, repetitions> rebuild{}, indexedTime{}, linearTime{};
    for (std::size_t run = 0; run < repetitions; ++run) {
        const auto started = Clock::now();
        interest.rebuild(world);
        rebuild[run] = std::chrono::duration<double, std::nano>(Clock::now() - started).count();
        if (run % 2 == 0) {
            indexedTime[run] = measure_queries(queries, indexed);
            linearTime[run] = measure_queries(queries, linear);
        } else {
            linearTime[run] = measure_queries(queries, linear);
            indexedTime[run] = measure_queries(queries, indexed);
        }
    }
    const auto median = [](auto &samples) {
        std::ranges::sort(samples);
        return samples[samples.size() / 2];
    };
    std::cout << name << ',' << world.size() << ',' << observers << ',' << repetitions << ','
              << median(rebuild) << ',' << median(indexedTime) << ',' << median(linearTime) << '\n';
}
} // namespace

int main() {
    std::cout << "scene,entities,observers,repetitions,rebuild_ns,indexed_ns_per_query,linear_ns_per_query\n";
    measure("small", 8, 8000);
    measure("spread", 32, 8000);
    measure("dense", 32, 750);
}
// ROCLIC
