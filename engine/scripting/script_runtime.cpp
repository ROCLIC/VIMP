// ROCLIC
#include "engine/scripting/script_runtime.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <sol/sol.hpp>
#include <stdexcept>

namespace vimp {
namespace {
constexpr std::size_t memory_limit = 2 * 1024 * 1024;
constexpr unsigned hook_spacing = 1000;
constexpr unsigned max_hook_calls = 25;
constexpr unsigned max_world_operations = 8;
using ScriptClock = std::chrono::steady_clock;
struct LuaCloser {
    void operator()(lua_State *state) const noexcept { lua_close(state); }
};
} // namespace

struct ScriptRuntime::Context {
    explicit Context(IGameAdapter &adapter) : world(adapter) {
#if LUA_VERSION_NUM >= 505
        vm.reset(lua_newstate(allocate, this, luaL_makeseed(nullptr)));
#else
        vm.reset(lua_newstate(allocate, this));
#endif
        if (!vm)
            throw std::runtime_error("Cannot allocate Lua state");
        *static_cast<Context **>(lua_getextraspace(vm.get())) = this;
        // Install bindings before running untrusted script statements.
        sol::state_view lua(vm.get());
        lua.open_libraries(sol::lib::math);
        auto api = lua.create_named_table("world");
        api.set_function("spawn_object",
                         [this](double x, double y, double z) { return spawn({x, y, z}); });
        api.set_function("set_position", [this](lua_Integer handle, double x, double y, double z) {
            if (!allow_operation())
                return false;
            for (const auto &entity : owned) {
                if (entity.handle == handle && entity.id)
                    return world.update_entity(entity.id, {x, y, z});
            }
            return false;
        });
        api.set_function("remove", [this](lua_Integer handle) {
            if (!allow_operation())
                return false;
            for (auto &entity : owned) {
                if (entity.handle == handle && entity.id) {
                    const auto removed = world.despawn_entity(entity.id);
                    entity = {};
                    return removed;
                }
            }
            return false;
        });
    }

    ~Context() {
        for (const auto &entity : owned) {
            if (entity.id) {
                try {
                    world.despawn_entity(entity.id);
                } catch (...) {
                    // Adapter exceptions cannot escape runtime destruction.
                }
            }
        }
    }

    static void *allocate(void *userdata, void *pointer, std::size_t oldSize, std::size_t newSize) {
        auto &context = *static_cast<Context *>(userdata);
        const auto current = pointer ? oldSize : 0;
        if (newSize == 0) {
            std::free(pointer);
            context.allocated -= current;
            return nullptr;
        }
        if (newSize > memory_limit - (context.allocated - current))
            return nullptr;
        auto *resized = std::realloc(pointer, newSize);
        if (resized)
            context.allocated = context.allocated - current + newSize;
        return resized;
    }

    static void execution_hook(lua_State *lua, lua_Debug *) {
        auto &context = **static_cast<Context **>(lua_getextraspace(lua));
        if (++context.hookCalls >= max_hook_calls || ScriptClock::now() >= context.deadline)
            luaL_error(lua, "Script execution budget exceeded");
    }

    // ROCLIC
    void call(int arguments) {
        hookCalls = 0;
        operations = 0;
        deadline = ScriptClock::now() + std::chrono::milliseconds(5);
        lua_sethook(vm.get(), execution_hook, LUA_MASKCOUNT, hook_spacing);
        const int status = lua_pcall(vm.get(), arguments, 0, 0);
        lua_sethook(vm.get(), nullptr, 0, 0);
        if (status != LUA_OK)
            throw std::runtime_error(take_error());
    }

    std::string take_error() const {
        auto *lua = vm.get();
        std::string text = "Lua error";
        if (lua_type(lua, -1) == LUA_TSTRING) {
            std::size_t length = 0;
            const auto *message = lua_tolstring(lua, -1, &length);
            text.assign(message, std::min<std::size_t>(length, 240));
            for (auto &character : text) {
                if (character < ' ' || character == '\x7f')
                    character = ' ';
            }
        }
        lua_pop(lua, 1);
        return text;
    }

    bool get_callback(const char *name) const {
        auto *lua = vm.get();
        const int type = lua_getglobal(lua, name);
        if (type == LUA_TFUNCTION)
            return true;
        lua_pop(lua, 1);
        if (type != LUA_TNIL)
            throw std::invalid_argument(std::string(name) + " must be a function");
        return false;
    }

    std::optional<lua_Integer> spawn(Position position) {
        if (!allow_operation() || nextHandle == std::numeric_limits<lua_Integer>::max())
            return std::nullopt;
        for (auto &entity : owned) {
            if (entity.id)
                continue;
            const auto id = world.spawn_entity(position, EntityKind::Object);
            if (!id)
                return std::nullopt;
            entity = {nextHandle++, *id};
            return entity.handle;
        }
        return std::nullopt;
    }

    bool allow_operation() {
        if (operations >= max_world_operations)
            return false;
        ++operations;
        return true;
    }

    struct OwnedEntity {
        lua_Integer handle = 0;
        EntityId id = 0;
    };
    IGameAdapter &world;
    std::size_t allocated = 0;
    std::unique_ptr<lua_State, LuaCloser> vm;
    std::array<OwnedEntity, 4> owned{};
    lua_Integer nextHandle = 1;
    unsigned operations = 0;
    unsigned hookCalls = 0;
    ScriptClock::time_point deadline{};
};

ScriptRuntime::ScriptRuntime(IGameAdapter &world) : world_(world) {}
ScriptRuntime::~ScriptRuntime() = default;

void ScriptRuntime::start(std::string_view source) {
    if (active())
        throw std::logic_error("Script already running");
    if (source.empty() || source.size() > max_script_bytes)
        throw std::invalid_argument("Script must have 1..65536 bytes");
    auto staging = std::make_unique<Context>(world_);
    if (luaL_loadbufferx(staging->vm.get(), source.data(), source.size(), "@resource", "t") !=
        LUA_OK)
        throw std::runtime_error(staging->take_error());
    staging->call(0);
    if (staging->get_callback("on_start"))
        staging->call(0);
    context_ = std::move(staging);
}

void ScriptRuntime::tick(double elapsedSeconds) {
    if (!context_)
        return;
    if (!std::isfinite(elapsedSeconds) || elapsedSeconds < 0.0)
        throw std::invalid_argument("Invalid script tick duration");
    try {
        if (context_->get_callback("on_tick")) {
            lua_pushnumber(context_->vm.get(), elapsedSeconds);
            context_->call(1);
        }
    } catch (...) {
        stop();
        throw;
    }
}

void ScriptRuntime::stop() noexcept { context_.reset(); }
bool ScriptRuntime::active() const noexcept { return context_ != nullptr; }

std::string read_script_source(const std::filesystem::path &path) {
    if (path.extension() != ".lua" || !std::filesystem::is_regular_file(path))
        throw std::invalid_argument("Expected a regular .lua file");
    std::ifstream input(path, std::ios::binary);
    if (!input)
        throw std::runtime_error("Cannot open script file");
    std::string source(max_script_bytes + 1, '\0');
    input.read(source.data(), static_cast<std::streamsize>(source.size()));
    if (input.bad() || input.gcount() == 0 ||
        input.gcount() > static_cast<std::streamsize>(max_script_bytes))
        throw std::runtime_error("Cannot read script within the size limit");
    source.resize(static_cast<std::size_t>(input.gcount()));
    return source;
}
} // namespace vimp
// ROCLIC
