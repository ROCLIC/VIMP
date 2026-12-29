// ROCLIC
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#elif defined(__linux__)
#include <unistd.h>
#include <fstream>
#endif
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/entities/entity_store.hpp"
#include "engine/protocol/protocol.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory_resource>
#include <numeric>
#include <stdexcept>
#include <string_view>

namespace {
using namespace vimp;
using Clock = std::chrono::steady_clock;
using World = protocol::WorldEntity;

void check(bool value) {
    if (!value)
        throw std::runtime_error("Entity benchmark invariant failed");
}

std::size_t resident() {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS memory{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory)))
        return memory.WorkingSetSize;
#elif defined(__linux__)
    std::size_t total = 0, rss = 0;
    const auto pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize > 0 && std::ifstream("/proc/self/statm") >> total >> rss)
        return rss * static_cast<std::size_t>(pageSize);
#endif
    return 0;
}

struct Counter : std::pmr::memory_resource {
    std::size_t calls = 0, bytes = 0, live = 0, peak = 0;
    void *do_allocate(std::size_t length, std::size_t alignment) override {
        auto *data = std::pmr::new_delete_resource()->allocate(length, alignment);
        ++calls;
        bytes += length;
        live += length;
        peak = std::max(peak, live);
        return data;
    }
    void do_deallocate(void *data, std::size_t length, std::size_t alignment) override {
        live -= length;
        std::pmr::new_delete_resource()->deallocate(data, length, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource &other) const noexcept override {
        return this == &other;
    }
};

double elapsed(Clock::time_point start) {
    return std::chrono::duration<double, std::micro>(Clock::now() - start).count();
}

void memory(std::string_view mode, int rounds) {
    constexpr std::size_t count = 500, width = 64;
    Counter counter;
    std::size_t rss = 0;
    double time = 0;
    std::uint64_t checksum = 0;
    {
        std::optional<std::pmr::unsynchronized_pool_resource> pool;
        std::pmr::memory_resource *resource = &counter;
        if (mode == "pool")
            resource = &pool.emplace(std::pmr::pool_options{32, width * sizeof(World)}, &counter);
        std::vector<std::pmr::vector<World>> views;
        views.reserve(count);
        for (int round = 0; round < rounds; ++round) {
            auto start = Clock::now();
            for (std::size_t i = 0; i < count; ++i) {
                if (views.size() == i)
                    views.emplace_back(resource);
                auto &view = views[i];
                check(view.empty());
                if (mode != "growth")
                    view.reserve(width);
                for (std::size_t j = 1; j <= width; ++j)
                    view.push_back({{i + j, round, 0, 0}, EntityKind::Player});
                checksum += view[(i + static_cast<std::size_t>(round)) % width].position.id;
            }
            time += elapsed(start);
            rss = std::max(rss, resident());
            start = Clock::now();
            if (mode == "reuse") {
                for (auto &view : views)
                    view.clear();
            } else {
                views.clear();
            }
            time += elapsed(start);
        }
        std::cout << mode << ',' << count << ',' << rounds << ',' << time << ',' << checksum
                  << ',' << counter.calls << ',' << counter.bytes
                  << ',' << counter.peak << ',' << rss << '\n';
    }
    std::uint64_t expected = 0;
    for (int round = 0; round < rounds; ++round)
        for (std::size_t i = 0; i < count; ++i)
            expected += i + (i + static_cast<std::size_t>(round)) % width + 1;
    check(counter.live == 0 && checksum == expected);
}

// ROCLIC
void recycle(bool reuse, int rounds) {
    EntityStore store(1);
    EntityId previous = 0;
    const auto start = Clock::now();
    for (int i = 0; i < rounds; ++i) {
        std::optional<EntityStore> temporary;
        auto &world = reuse ? store : temporary.emplace(1);
        const auto id = world.spawn({}, EntityKind::Vehicle).value();
        if (reuse && previous)
            check(previous != id && !world.find(previous));
        const auto entity = world.find(id).value();
        check(entity.vehicle == VehicleState{} && entity.position == Position{} &&
              entity.state == EntityState::Idle && entity.animation == Animation{} &&
              entity.status == ActorStatus{});
        auto state = entity.vehicle;
        state.fuelMl = 3;
        check(world.set_vehicle(id, state) && world.update(id, {1, 2, 3}));
        check(world.despawn(id) && !world.find(id));
        previous = id;
    }
    std::cout << (reuse ? "recycle" : "recreate") << ",1," << rounds << ',' << elapsed(start)
              << ',' << previous << ",,,,\n";
}

template<class F>
double measure(std::string_view name, std::size_t count, int rounds, F fn) {
    const auto start = Clock::now();
    double sum = 0;
    for (int r = 0; r < rounds; ++r)
        sum += fn(r);
    const auto us = elapsed(start);
    std::cout << name << ',' << count << ',' << rounds << ',' << us << ',' << sum << ",,,,\n";
    return sum;
}

void components(std::size_t count, int rounds) {
    EntityStore store(count);
    std::vector<Entity> dense;
    for (std::size_t i = 0; i < count; ++i)
        dense.push_back(store.find(store.spawn({static_cast<double>(i), 0, 0}).value()).value());
    std::vector<Position> compact(count);
    auto update = [&](bool ecs, int r) {
        double sum = 0;
        for (std::size_t i = 0; i < count; ++i) {
            Position point{static_cast<double>(i), static_cast<double>(r), 1};
            if (ecs)
                check(store.update(dense[i].id, point));
            else {
                EntityStore::validate_position(point);
                dense[i].position = point;
            }
            sum += point.x;
        }
        return sum;
    };
    const double flat = measure("dense_update", count, rounds, [&](int r) { return update(false, r); });
    check(flat == measure("store_update", count, rounds, [&](int r) { return update(true, r); }));
    const double read = measure("store_lookup", count, rounds, [&](int r) {
        double sum = 0;
        for (const auto &entity : dense) {
            const auto p = store.position(entity.id).value();
            check(p == entity.position);
            sum += p.x + r;
        }
        return sum;
    });
    MockGameAdapter adapter(false, count);
    adapter.initialize();
    std::vector<EntityId> ids;
    ids.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
        ids.push_back(adapter.spawn_entity({static_cast<double>(i), 0, 0}).value());
    check(!adapter.spawn_entity({}));
    check(flat == measure("mock_update", count, rounds, [&](int r) {
        double sum = 0;
        for (std::size_t i = 0; i < count; ++i) {
            Position point{static_cast<double>(i), static_cast<double>(r), 1};
            check(adapter.update_entity(ids[i], point));
            sum += point.x;
        }
        return sum;
    }));
    check(read == measure("mock_lookup", count, rounds, [&](int r) {
        double sum = 0;
        for (std::size_t i = 0; i < count; ++i) {
            const auto point = adapter.position(ids[i]).value();
            check(point == dense[i].position);
            sum += point.x + r;
        }
        return sum;
    }));
    const auto snapshot = store.entities();
    check(snapshot.size() == count);
    for (std::size_t i = 0; i < count; ++i)
        compact[i] = snapshot[i].position;
    auto scan = [&](const auto &rows, int r) {
        double sum = 0;
        for (const auto &row : rows)
            sum += row.position.x + r;
        return sum;
    };
    check(read == measure("store_snapshot", count, rounds, [&](int r) { return scan(store.entities(), r); }));
    check(read == measure("mock_snapshot", count, rounds, [&](int r) {
        auto copy = adapter.entities();
        check(copy.size() == count);
        return scan(copy, r);
    }));
    adapter.shutdown();
    check(read == measure("dense_snapshot", count, rounds, [&](int r) {
        auto copy = dense;
        return scan(copy, r);
    }));
    check(read == measure("array_entities", count, rounds, [&](int r) { return scan(snapshot, r); }));
    check(read == measure("array_positions", count, rounds, [&](int r) {
        double sum = 0;
        for (const auto &p : compact)
            sum += p.x + r;
        return sum;
    }));
}
} // namespace

int main(int argc, char **) {
    const bool quick = argc > 1;
    std::cout << "mode,count,rounds,elapsed_us,checksum,allocations,bytes,peak_bytes,rss_bytes\n";
    for (auto mode : {"growth", "reserve", "pool", "reuse"})
        memory(mode, quick ? 3 : 100);
    for (bool reuse : {false, true})
        recycle(reuse, quick ? 32 : 5000);
    for (std::size_t count : {64U, 500U, 1024U})
        components(count, quick ? 5 : 2000);
    std::cout << "entity_stride," << sizeof(Entity) << ",,,,,,,\nposition_stride," << sizeof(Position)
              << ",,,,,,,\n";
}
// ROCLIC
