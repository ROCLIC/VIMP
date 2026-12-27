// ROCLIC
#include "engine/scripting/script_runtime.hpp"
#include "engine/natives/registry.hpp"
#include "engine/core/resource_event.hpp"
#include "engine/scripting/record_codec.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <set>
#include <sol/sol.hpp>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

namespace vimp {
namespace {
constexpr unsigned hook_spacing = 1000;
constexpr unsigned max_world_operations = 8;
constexpr unsigned max_log_messages = 8;
constexpr std::size_t max_log_bytes = 240;
constexpr std::size_t max_timers = 16;
constexpr std::size_t max_due_timers = 4;
constexpr std::size_t max_pending_events = 16;
constexpr unsigned max_events_sent = 8;
constexpr unsigned max_events_per_tick = 4;
constexpr unsigned max_player_changes_per_tick = 8;
constexpr std::size_t max_registered_topics = 8;
using TopicSet = std::set<std::string, std::less<>>;
using ScriptClock = std::chrono::steady_clock;
struct LuaCloser {
    void operator()(lua_State *state) const noexcept { lua_close(state); }
};
} // namespace

struct ScriptRuntime::Context {
    explicit Context(IGameAdapter *adapter, const LogSink &output, const RequestSink &events,
                     const NetworkSink &network, const StorageSink &storageSink,
                     const TransactionSink &transactionSink,
                     ResourceSettings config, ResourceFiles assets, ResourceBudget limits, bool accounts)
        : world(adapter), log(output), send(events), sendNetwork(network), storage(storageSink),
          settings(std::move(config)), fileData(std::move(assets)), budget(limits) {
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
        if (world) {
            auto api = lua.create_named_table("world");
            api.set_function("spawn_vehicle", [this](double x, double y, double z) {
                return spawn({x, y, z}, EntityKind::Vehicle);
            });
            api.set_function("spawn_object",
                             [this](double x, double y, double z) { return spawn({x, y, z}); });
            api.set_function("owner", [this](lua_Integer handle) -> std::optional<std::string> {
                if (!currentRoster || !currentRoster->owner || !owned_position(handle))
                    return std::nullopt;
                for (const auto &entry : owned)
                    if (entry.id && entry.handle == handle)
                        return std::to_string(currentRoster->owner(entry.id));
                return std::nullopt;
            });
            api.set_function("exists", [this](lua_Integer handle) {
                return owned_position(handle).has_value();
            });
            api.set_function("get_position", [this](lua_Integer handle)
                -> std::tuple<std::optional<double>, std::optional<double>, std::optional<double>> {
                if (auto point = owned_position(handle))
                    return {point->x, point->y, point->z};
                return {};
            });
            api.set_function("set_position",
                             [this](lua_Integer handle, double x, double y, double z) {
                                 if (!allow_operation())
                                     return false;
                                 for (const auto &entity : owned) {
                                     if (entity.handle == handle && entity.id) {
                                         try {
                                             return world->update_entity(entity.id, {x, y, z});
                                         } catch (const std::invalid_argument &) {
                                             return false;
                                         }
                                     }
                                 }
                                 return false;
                             });
            api.set_function("remove", [this](lua_Integer handle) {
                if (!allow_operation())
                    return false;
                for (auto &entity : owned) {
                    if (entity.handle == handle && entity.id) {
                        const auto removed = world->despawn_entity(entity.id);
                        entity = {};
                        return removed;
                    }
                }
                return false;
            });
        }
        lua_newtable(vm.get());
        lua_pushcfunction(vm.get(), native_call);
        lua_setfield(vm.get(), -2, "call");
        lua_setglobal(vm.get(), "native");
        lua_newtable(vm.get());
        lua_pushcfunction(vm.get(), records::pack);
        lua_setfield(vm.get(), -2, "pack");
        lua_pushcfunction(vm.get(), records::unpack);
        lua_setfield(vm.get(), -2, "unpack");
        lua_setglobal(vm.get(), "records");
        auto roster = lua.create_named_table("players");
        roster.set_function("count", [this] { return sessions.size(); });
        roster.set_function(
            "get",
            [this](lua_Integer index)
                -> std::tuple<std::optional<std::string>, std::optional<std::string_view>> {
                if (index < 1 || static_cast<std::uint64_t>(index) > sessions.size())
                    return {std::nullopt, std::nullopt};
                const auto &entry = sessions[static_cast<std::size_t>(index - 1)];
                return {std::to_string(entry.id), std::string_view(entry.name)};
            });
        roster.set_function("name", [this](std::string_view peer) -> std::optional<std::string_view> {
            if (const auto *entry = find_session(peer))
                return entry->name;
            return std::nullopt;
        });
        if (world && accounts) {
            roster.set_function("account", [this](std::string_view peer) -> std::optional<lua_Integer> {
                if (const auto *entry = find_session(peer); entry && entry->accountId)
                    return entry->accountId;
                return std::nullopt;
            });
        }
        roster.set_function("ping", [this](std::string_view peer) -> std::optional<double> {
            if (const auto *entry = find_session(peer))
                return entry->pingMs;
            return std::nullopt;
        });
        auto fileApi = lua.create_named_table("files");
        fileApi.set_function("read", [this](std::string_view name)
                             -> std::optional<std::string_view> {
            if (const auto found = fileData.find(name); found != fileData.end())
                return found->second;
            return std::nullopt;
        });
        auto console = lua.create_named_table("console");
        console.set_function("info",
                             [this](std::string_view message) { return write_log(message); });
        auto configApi = lua.create_named_table("settings");
        configApi.set_function("number",
                               [this](std::string_view key) { return setting<double>(key); });
        configApi.set_function("flag", [this](std::string_view key) { return setting<bool>(key); });
        configApi.set_function("text",
                               [this](std::string_view key) { return setting<std::string>(key); });
        lua_newtable(vm.get());
        lua_pushcfunction(vm.get(), create_task);
        lua_setfield(vm.get(), -2, "create");
        lua_pushcfunction(vm.get(), wait_task);
        lua_setfield(vm.get(), -2, "wait");
        lua_pushcfunction(vm.get(), cancel_task);
        lua_setfield(vm.get(), -2, "cancel");
        lua_setglobal(vm.get(), "threads");
        auto timerApi = lua.create_named_table("timers");
        timerApi.set_function("now", [this] { return simulationTime; });
        timerApi.set_function("after", [this](double seconds, sol::main_function callback) {
            return schedule_timer(seconds, std::move(callback));
        });
        timerApi.set_function("cancel", [this](lua_Integer id) {
            const auto timer = std::ranges::find(timers, id, &Timer::id);
            if (timer == timers.end())
                return false;
            timers.erase(timer);
            return true;
        });
        auto eventApi = lua.create_named_table("events");
        eventApi.set_function("add", [this](std::string_view name, sol::main_function fn)
                                   -> std::optional<lua_Integer> {
            if (!valid_resource_name(name) || !fn.valid() || handlers.size() >= max_registered_topics ||
                nextHandler == std::numeric_limits<lua_Integer>::max())
                return std::nullopt;
            const auto id = nextHandler++;
            handlers.push_back({id, std::string(name), std::move(fn)});
            return id;
        });
        eventApi.set_function("remove", [this](lua_Integer id) {
            return std::erase_if(handlers, [id](const auto &item) { return item.id == id; }) != 0;
        });
        eventApi.set_function("trigger", [this](std::string_view name, const sol::object &value) {
            if (eventsSent >= max_events_sent || !valid_resource_name(name))
                return false;
            ++eventsSent;
            auto payload = event_value(value);
            return payload && enqueue({{}, std::string(name), std::move(payload)});
        });
        eventApi.set_function("emit", [this](std::string_view target, std::string_view name,
                                             const sol::object &value) {
            return emit_event(ScriptEventKind::Local, target, name, value);
        });
        auto commands = lua.create_named_table("commands");
        commands.set_function("listen", [this](std::string_view name) {
            return register_topic(commandTopics, name);
        });
        commands.set_function("printable", [](const sol::object &value) {
            if (value.get_type() != sol::type::string)
                return false;
            const auto text = value.as<std::string_view>();
            return !text.empty() && text.size() <= max_resource_event_text_bytes &&
                   std::ranges::all_of(text, [](unsigned char c) { return c >= 32 && c <= 126; });
        });
        commands.set_function("arguments", [](std::string_view text, sol::this_state current) {
            auto args = sol::state_view(current).create_table();
            if (text.size() > max_resource_event_text_bytes)
                return args;
            int index = 1;
            while (!text.empty()) {
                const auto first = text.find_first_not_of(" \t");
                if (first == text.npos)
                    break;
                text.remove_prefix(first);
                const auto last = text.find_first_of(" \t");
                args[index++] = text.substr(0, last);
                if (last == text.npos)
                    break;
                text.remove_prefix(last);
            }
            return args;
        });
        commands.set_function("run", [this](std::string_view name, std::string_view text) {
            if (text.size() > max_resource_event_text_bytes || !commandTopics.contains(name))
                return false;
            return enqueue({{},
                            std::string(name),
                            ResourceSetting{std::string(text)},
                            ScriptEventKind::Command});
        });
        auto callbacks = lua.create_named_table("callbacks");
        callbacks.set_function("call", [this](std::string_view target, std::string_view name,
                                              const sol::object &value, sol::main_function fn) {
            if (!fn.valid() || requests.size() >= max_events_sent || nextRequest == 0 ||
                !emit_event(ScriptEventKind::ExportCall, target, name, value, nextRequest))
                return false;
            requests.push_back({nextRequest++, std::string(target), std::string(name), std::move(fn)});
            return true;
        });
        auto exports = lua.create_named_table("exports");
        exports.set_function("provide", [this](std::string_view name) {
            return register_topic(exportTopics, name);
        });
        exports.set_function("declare", [this](std::string_view name, const sol::object &fn) {
            if (fn.get_type() != sol::type::function || exportTopics.contains(name) ||
                !register_topic(exportTopics, name))
                throw std::invalid_argument("Invalid or duplicate declared export: " + std::string(name.substr(0, 32)));
        });
        exports.set_function("call", [this](std::string_view target, std::string_view name,
                                            const sol::object &value) {
            return emit_event(ScriptEventKind::ExportCall, target, name, value);
        });
        if (storage) {
            auto api = lua.create_named_table("storage");
            api.set_function("get", [this](std::string_view key) {
                return request_storage(StorageOperation::Get, key);
            });
            api.set_function("put", [this](std::string_view key, const sol::object &value) {
                auto payload = event_value(value);
                return payload ? request_storage(StorageOperation::Put, key, std::move(payload))
                               : std::optional<std::string>{};
            });
            if (transactionSink) {
                api.set_function("commit_checked", [transactionSink](const sol::object &input)
                        -> std::optional<std::string> {
                    if (input.get_type() != sol::type::table)
                        return {};
                    const auto entries = input.as<sol::table>();
                    const auto count = entries.size();
                    if (!count || count > 6)
                        return {};
                    std::vector<StorageChange> changes;
                    bool writes = false;
                    const auto decode = [](const sol::object &field,
                                           std::optional<ResourceSetting> &value) {
                        if (field.get_type() == sol::type::boolean)
                            return !field.as<bool>();
                        if (field.get_type() != sol::type::string)
                            return false;
                        auto text = field.as<std::string_view>();
                        if (text.size() > max_resource_event_text_bytes)
                            return false;
                        value = std::string(text);
                        return true;
                    };
                    for (const auto &pair : entries) {
                        if (pair.first.get_type() != sol::type::number ||
                            !pair.first.is<lua_Integer>() || pair.first.as<lua_Integer>() < 1 ||
                            static_cast<std::size_t>(pair.first.as<lua_Integer>()) > count ||
                            pair.second.get_type() != sol::type::table || changes.size() >= count)
                            return {};
                        const auto row = pair.second.as<sol::table>();
                        const auto key = row.raw_get<sol::object>("key");
                        if (key.get_type() != sol::type::string)
                            return {};
                        const auto name = key.as<std::string_view>();
                        if (!valid_resource_name(name) ||
                            std::ranges::find(changes, name, &StorageChange::key) != changes.end())
                            return {};
                        StorageChange change{std::string(name), {}, StorageCondition{}};
                        if (!decode(row.raw_get<sol::object>("before"), change.condition->expected) ||
                            !decode(row.raw_get<sol::object>("after"), change.value))
                            return {};
                        change.condition->verifyOnly = !change.value;
                        writes = writes || change.value.has_value();
                        changes.push_back(std::move(change));
                    }
                    if (writes && changes.size() == count)
                        if (const auto id = transactionSink(changes))
                            return std::to_string(*id);
                    return {};
                });
                api.set_function("put_pair", [this, transactionSink](std::string_view first,
                        const sol::object &a, std::string_view second,
                        const sol::object &b) -> std::optional<std::string> {
                    if (first == second || !valid_resource_name(first) || !valid_resource_name(second))
                        return {};
                    auto left = event_value(a);
                    auto right = event_value(b);
                    if (!left || !right)
                        return {};
                    const std::array changes{StorageChange{std::string(first), std::move(left)},
                                             StorageChange{std::string(second), std::move(right)}};
                    if (const auto id = transactionSink(changes))
                        return std::to_string(*id);
                    return {};
                });
            }
            api.set_function("erase", [this](std::string_view key) {
                return request_storage(StorageOperation::Erase, key);
            });
        }
        auto state = lua.create_named_table("state");
        state.set_function("get", [this](std::string_view key, sol::this_state current) {
            auto it = bag.find(key);
            if (it == bag.end())
                return sol::make_object(current, sol::nil);
            return std::visit([&](const auto &value) { return sol::make_object(current, value); },
                              it->second);
        });
        if (world) {
            state.set_function("set", [this](std::string_view key, const sol::object &value) {
                if (!valid_key(key) || (!bag.contains(key) && bag.size() >= max_registered_topics))
                    return false;
                auto payload = event_value(value);
                if (!payload)
                    return false;
                if (auto it = bag.find(key); it != bag.end() && it->second == *payload)
                    return true;
                bag.insert_or_assign(std::string(key), std::move(*payload));
                for (auto &sub : subscriptions)
                    if (sub.key == key)
                        sub.dirty = true;
                return true;
            });
            state.set_function("subscribe", [this](std::string_view peer, std::string_view key) {
                auto id = session_id(peer);
                if (!sendNetwork || !valid_key(key) || !id)
                    return false;
                for (auto &sub : subscriptions)
                    if (sub.peer == id && sub.key == key)
                        return true;
                if (subscriptions.size() >= 64)
                    return false;
                subscriptions.push_back({id, std::string(key), true});
                return true;
            });
            state.set_function("unsubscribe", [this](std::string_view peer, std::string_view key) {
                const auto id = session_id(peer);
                return std::erase_if(subscriptions, [&](const auto &sub) {
                    return sub.peer == id && sub.key == key;
                }) != 0;
            });
        }
        state.set_function("view", [](sol::main_function read, sol::main_function write,
                                      sol::this_state current) {
            sol::state_view lua(current);
            auto view = lua.create_table();
            auto meta = lua.create_table();
            meta[sol::meta_function::index] = std::move(read);
            meta[sol::meta_function::new_index] = std::move(write);
            view[sol::metatable_key] = meta;
            return view;
        });
        if (sendNetwork) {
            auto net = lua.create_named_table("net");
            net.set_function("listen", [this](std::string_view topic) {
                return !topic.starts_with(bagPrefix) && register_topic(networkTopics, topic);
            });
            net.set_function("send", [this](std::string_view peer, std::string_view topic,
                                            const sol::object &value) {
                if (peer.empty() || peer.size() > 20 || eventsSent >= max_events_sent ||
                    topic.starts_with(bagPrefix) || !valid_resource_name(topic))
                    return false;
                std::uint64_t session = 0;
                const auto end = peer.data() + peer.size();
                const auto [parsed, error] = std::from_chars(peer.data(), end, session);
                if (error != std::errc{} || parsed != end)
                    return false;
                ++eventsSent;
                auto payload = event_value(value);
                return payload && sendNetwork(session, topic, std::move(*payload));
            });
        }
    }

    // ROCLIC
    static constexpr std::string_view bagPrefix = "vimpbag_";
    struct Subscription {
        std::uint64_t peer;
        std::string key;
        bool dirty;
    };
    ResourceSettings bag;
    std::vector<Subscription> subscriptions;
    std::size_t bagCursor = 0;

    static bool valid_key(std::string_view key) {
        return valid_resource_name(key) && key.size() <= 32 - bagPrefix.size();
    }

    std::uint64_t session_id(std::string_view peer) const {
        const auto *entry = find_session(peer);
        return entry ? entry->id : 0;
    }

    const PlayerSession *find_session(std::string_view peer) const {
        std::uint64_t id = 0;
        if (peer.empty() || peer.size() > 20 || peer.front() == '0')
            return nullptr;
        const auto end = peer.data() + peer.size();
        auto [parsed, error] = std::from_chars(peer.data(), end, id);
        if (error != std::errc{} || parsed != end)
            return nullptr;
        auto it = std::ranges::lower_bound(sessions, id, {}, &PlayerSession::id);
        return it != sessions.end() && it->id == id ? &*it : nullptr;
    }

    void flush_state() {
        std::erase_if(subscriptions, [&](const auto &sub) {
            return std::ranges::find(sessions, sub.peer, &PlayerSession::id) == sessions.end();
        });
        for (auto remaining = subscriptions.size(); remaining && eventsSent < max_events_sent;
             --remaining) {
            bagCursor %= subscriptions.size();
            auto &sub = subscriptions[bagCursor++];
            if (!sub.dirty)
                continue;
            auto it = bag.find(sub.key);
            if (it != bag.end()) {
                ++eventsSent;
                sub.dirty = !sendNetwork(sub.peer, std::string(bagPrefix) + sub.key, it->second);
            }
        }
    }

    ~Context() {
        for (const auto &entity : owned) {
            if (entity.id) {
                try {
                    world->despawn_entity(entity.id);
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
        if (newSize > context.budget.heapKiB * 1024u - (context.allocated - current))
            return nullptr;
        auto *resized = std::realloc(pointer, newSize);
        if (resized) {
            context.allocated = context.allocated - current + newSize;
            context.peakAllocated = std::max(context.peakAllocated, context.allocated);
        }
        return resized;
    }

    LineProbe probe;
    static void execution_hook(lua_State *lua, lua_Debug *location) {
        auto &context = **static_cast<Context **>(lua_getextraspace(lua));
        if (location->event == LUA_HOOKLINE && context.probe) {
            const auto start = ScriptClock::now();
            try {
                context.probe(lua, location);
            } catch (...) {
                context.probe = {};
            }
            context.deadline += ScriptClock::now() - start;
            return;
        }
        if (++context.hookCalls >= context.budget.instructionBlocks || ScriptClock::now() >= context.deadline)
            luaL_error(lua, "Script execution budget exceeded");
    }

    // ROCLIC
    void reset_budget() {
        hookCalls = 0;
        operations = 0;
        eventsSent = 0;
        deadline = ScriptClock::now() + std::chrono::milliseconds(5);
    }

    void call(int arguments, int results = 0) {
        lua_sethook(vm.get(), execution_hook, LUA_MASKCOUNT | (probe ? LUA_MASKLINE : 0), hook_spacing);
        const int status = lua_pcall(vm.get(), arguments, results, 0);
        lua_sethook(vm.get(), nullptr, 0, 0);
        if (status != LUA_OK)
            throw std::runtime_error(take_error());
    }

    std::string take_error(lua_State *lua = nullptr) const {
        if (!lua)
            lua = vm.get();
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

    std::optional<ResourceSetting> dispatch(const char *callback, std::string_view first,
                                            std::string_view second,
                                            const ResourceSetting *payload = nullptr,
                                            bool hasValueArgument = false, int results = 0,
                                            const sol::main_function *handler = nullptr,
                                            std::string_view diagnostic = {}) {
        struct Arguments {
            const char *callback;
            std::string_view first;
            std::string_view second;
            const ResourceSetting *payload;
            bool hasValueArgument;
            int results;
            std::string_view diagnostic;
        } arguments{callback, first, second, payload, hasValueArgument, results, diagnostic};
        auto *lua = vm.get();
        // Build string arguments inside the protected call so hitting the Lua memory limit
        // can stop just this resource.
        lua_pushcfunction(lua, [](lua_State *state) {
            const auto &args = *static_cast<const Arguments *>(lua_touserdata(state, 1));
            const auto type = args.callback ? lua_getglobal(state, args.callback)
                                            : lua_type(state, 2);
            if (type == LUA_TNIL)
                return 0;
            if (type != LUA_TFUNCTION)
                return luaL_error(state, "%s must be a function", args.callback);
            lua_pushlstring(state, args.first.data(), args.first.size());
            lua_pushlstring(state, args.second.data(), args.second.size());
            if (args.payload) {
                if (const auto *text = std::get_if<std::string>(args.payload))
                    lua_pushlstring(state, text->data(), text->size());
                else if (const auto *number = std::get_if<double>(args.payload))
                    lua_pushnumber(state, *number);
                else
                    lua_pushboolean(state, std::get<bool>(*args.payload));
            } else if (args.hasValueArgument) {
                lua_pushnil(state);
            }
            int count = args.payload || args.hasValueArgument ? 3 : 2;
            if (!args.diagnostic.empty()) {
                lua_pushlstring(state, args.diagnostic.data(), args.diagnostic.size());
                ++count;
            }
            lua_call(state, count, args.results);
            return args.results;
        });
        lua_pushlightuserdata(lua, &arguments);
        if (handler)
            handler->push();
        call(handler ? 2 : 1, results);
        if (!results)
            return std::nullopt;
        auto result = stack_value(lua);
        lua_pop(lua, 1);
        return result;
    }

    std::string uiOwner;
    TopicSet uiTopics;
    std::vector<std::pair<std::string, ResourceSetting>> uiMessages;

    void bind_interface(std::string owner) {
        uiOwner = std::move(owner);
        sol::state_view lua(vm.get());
        auto ui = lua.create_named_table("nui");
        ui.set_function("listen", [this](std::string_view topic) {
            return register_topic(uiTopics, topic);
        });
        ui.set_function("send", [this](std::string_view topic, const sol::object &input) {
            if (!valid_resource_name(topic) || uiMessages.size() >= max_pending_events)
                return false;
            auto value = event_value(input);
            if (!value)
                return false;
            uiMessages.emplace_back(std::string(topic), std::move(*value));
            return true;
        });
    }

    static int native_call(lua_State *lua) {
        auto &self = **static_cast<Context **>(lua_getextraspace(lua));
        const auto fail = [lua](std::string_view error) {
            lua_pushnil(lua);
            lua_pushlstring(lua, error.data(), error.size());
            return 2;
        };
        const int count = lua_gettop(lua);
        if (count < 3 || count > 11)
            return fail("invalid_arguments");
        for (int i = 1; i <= 3; ++i) {
            if (!lua_isinteger(lua, i) || lua_tointeger(lua, i) < 0 ||
                lua_tointeger(lua, i) > (i == 1 ? 4294967295LL : 65535LL))
                return fail("invalid_header");
        }
        const auto id = static_cast<natives::Id>(lua_tointeger(lua, 1));
        const natives::Version version{static_cast<std::uint16_t>(lua_tointeger(lua, 2)),
                                       static_cast<std::uint16_t>(lua_tointeger(lua, 3))};
        // Keep C++ values out of scope when Lua allocates the response.
        std::array<char, max_resource_event_text_bytes> text{};
        std::size_t length = 0;
        std::string_view error;
        try {
            std::array<natives::Value, 8> args;
            for (int i = 4; i <= count; ++i) {
                lua_pushvalue(lua, i);
                auto value = stack_value(lua);
                lua_pop(lua, 1);
                if (!value) {
                    error = "invalid_arguments";
                    break;
                }
                args[static_cast<std::size_t>(i - 4)] = std::move(*value);
            }
            if (error.empty()) {
                const auto result = self.registry.call(id, {args.data(), static_cast<std::size_t>(count - 3)},
                                                       self.nativeAccess, version);
                if (auto *failure = std::get_if<natives::Failure>(&result)) {
                    error = failure->reason;
                } else {
                    const auto &value = std::get<natives::Value>(result);
                    if (auto *number = std::get_if<double>(&value)) {
                        lua_pushnumber(lua, *number);
                        return 1;
                    }
                    if (auto *flag = std::get_if<bool>(&value)) {
                        lua_pushboolean(lua, *flag);
                        return 1;
                    }
                    const auto &bytes = std::get<std::string>(value);
                    length = bytes.size();
                    std::ranges::copy(bytes, text.begin());
                }
            }
        } catch (...) {
            error = "dispatch_failed";
        }
        if (!error.empty())
            return fail(error);
        lua_pushlstring(lua, text.data(), length);
        return 1;
    }

    static std::optional<ResourceSetting> stack_value(lua_State *lua) {
        switch (lua_type(lua, -1)) {
        case LUA_TBOOLEAN:
            return lua_toboolean(lua, -1) != 0;
        case LUA_TNUMBER: {
            const auto number = lua_tonumber(lua, -1);
            if (std::isfinite(number))
                return number;
            break;
        }
        case LUA_TSTRING: {
            std::size_t length = 0;
            const auto *text = lua_tolstring(lua, -1, &length);
            if (length <= max_resource_event_text_bytes)
                return std::string(text, length);
            break;
        }
        default:
            break;
        }
        return std::nullopt;
    }

    std::optional<ResourceSetting> event_value(const sol::object &value) const {
        if (!value.valid())
            return std::nullopt;
        auto *state = value.lua_state();
        value.push();
        auto result = stack_value(state);
        lua_pop(state, 1);
        return result;
    }

    static bool register_topic(TopicSet &topics, std::string_view name) {
        if (!valid_resource_name(name))
            return false;
        if (topics.contains(name))
            return true;
        if (topics.size() >= max_registered_topics)
            return false;
        topics.emplace(name);
        return true;
    }

    bool emit_event(ScriptEventKind kind, std::string_view target, std::string_view name,
                    const sol::object &value, std::uint64_t request = 0) {
        if (!send || eventsSent >= max_events_sent || !valid_resource_name(target) ||
            !valid_resource_name(name))
            return false;
        ++eventsSent;
        auto payload = event_value(value);
        return payload && send(kind, target, name, std::move(payload), request);
    }

    bool enqueue(ScriptEvent event) {
        if (event.kind == ScriptEventKind::Network && event.name.starts_with(bagPrefix)) {
            const auto key = event.name.substr(bagPrefix.size());
            if (world || event.peer || !valid_key(key) || !event.value ||
                !valid_resource_event_value(*event.value) ||
                (!bag.contains(key) && bag.size() >= max_registered_topics))
                return false;
            bag.insert_or_assign(key, std::move(*event.value));
            return true;
        }
        // One extra reply slot per outstanding callback, even under event pressure.
        if (event.kind == ScriptEventKind::ExportResult && event.request) {
            auto request = std::ranges::find(requests, event.request, &Request::id);
            if (request == requests.end() || request->queued || request->target != event.sender ||
                request->name != event.name || pendingEvents.size() >= max_pending_events + max_events_sent)
                return false;
            request->queued = true;
        } else if (pendingEvents.size() >= max_pending_events)
            return false;
        if (event.kind == ScriptEventKind::Network && !networkTopics.contains(event.name))
            return false;
        if (event.kind == ScriptEventKind::Command && !commandTopics.contains(event.name))
            return false;
        if (event.kind == ScriptEventKind::ExportCall && !exportTopics.contains(event.name))
            return false;
        pendingEvents.push_back(std::move(event));
        return true;
    }

    std::optional<std::string> request_storage(StorageOperation operation, std::string_view key,
                                               std::optional<ResourceSetting> value = {}) {
        if (const auto request = storage(operation, key, std::move(value)))
            return std::to_string(*request);
        return std::nullopt;
    }

    struct Handler {
        lua_Integer id;
        std::string topic;
        sol::main_function fn;
    };
    lua_Integer nextHandler = 1;

    void notify_handlers(std::string_view sender, const ScriptEvent &event) {
        std::array<lua_Integer, max_registered_topics> ids{};
        std::size_t count = 0;
        for (const auto &handler : handlers)
            if (handler.topic == event.name)
                ids[count++] = handler.id;
        for (std::size_t i = 0; i < count; ++i) {
            auto handler = std::ranges::find(handlers, ids[i], &Handler::id);
            if (handler != handlers.end()) {
                auto fn = handler->fn;
                dispatch(nullptr, sender, event.name, event.value ? &*event.value : nullptr,
                         true, 0, &fn);
            }
        }
    }

    void deliver_events() {
        for (unsigned i = 0;
             i < max_events_per_tick && readyEvents > 0 && ScriptClock::now() < deadline; ++i) {
            auto event = std::move(pendingEvents.front());
            pendingEvents.pop_front();
            --readyEvents;
            const auto *payload = event.value ? &*event.value : nullptr;
            switch (event.kind) {
            case ScriptEventKind::Local:
                notify_handlers(event.sender, event);
                dispatch("on_resource_event", event.sender, event.name, payload);
                break;
            case ScriptEventKind::Network: {
                const auto session =
                    std::ranges::lower_bound(sessions, event.peer, {}, &PlayerSession::id);
                if (event.peer == 0 || (session != sessions.end() && session->id == event.peer)) {
                    const auto peer = std::to_string(event.peer);
                    notify_handlers(peer, event);
                    dispatch("on_network_event", peer, event.name, payload);
                }
                break;
            }
            case ScriptEventKind::Command:
                if (payload) {
                    if (const auto *text = std::get_if<std::string>(payload))
                        dispatch("on_command", event.name, *text);
                }
                break;
            case ScriptEventKind::ExportCall: {
                auto result = dispatch("on_export", event.sender, event.name, payload, true, 1);
                if (send)
                    send(ScriptEventKind::ExportResult, event.sender, event.name,
                         std::move(result), event.request);
                break;
            }
            case ScriptEventKind::ExportResult:
                if (event.request) {
                    auto request = std::ranges::find(requests, event.request, &Request::id);
                    if (request != requests.end()) {
                        auto fn = std::move(request->handler);
                        requests.erase(request);
                        dispatch(nullptr, event.sender, payload ? "ok" : "no_result", payload,
                                 true, 0, &fn);
                    }
                } else {
                    dispatch("on_export_result", event.sender, event.name, payload, true);
                }
                break;
            case ScriptEventKind::StorageResult:
                dispatch("on_storage_result", event.sender, event.name, payload, true, 0, nullptr,
                         storage_diagnostic(event.storageFault));
                break;
            }
        }
    }

    void deliver_player_changes(PlayerRoster roster) {
        if (!roster.changes)
            return;
        const auto oldest = roster.revision - static_cast<std::uint64_t>(roster.changes->size());
        deliveredRevision = std::max(deliveredRevision, oldest);
        for (unsigned i = 0; i < max_player_changes_per_tick &&
                             deliveredRevision < roster.revision && ScriptClock::now() < deadline;
             ++i) {
            const auto &change = (*roster.changes)[deliveredRevision - oldest];
            dispatch(change.kind == PlayerChangeKind::Joined ? "on_player_joined"
                                                             : "on_player_left",
                     std::to_string(change.session.id), change.session.name);
            ++deliveredRevision;
        }
    }

    std::optional<Position> owned_position(lua_Integer handle) {
        if (allow_operation())
            for (const auto &entity : owned)
                if (entity.id && entity.handle == handle)
                    return world->position(entity.id);
        return std::nullopt;
    }

    std::optional<lua_Integer> spawn(Position position, EntityKind kind = EntityKind::Object) {
        if (!allow_operation() || nextHandle == std::numeric_limits<lua_Integer>::max())
            return std::nullopt;
        for (auto &entity : owned) {
            if (entity.id)
                continue;
            std::optional<EntityId> id;
            try {
                id = world->spawn_entity(position, kind);
            } catch (const std::invalid_argument &) {
                return std::nullopt;
            }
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

    bool write_log(std::string_view message) {
        if (!log || message.empty() || message.size() > max_log_bytes)
            return false;
        const auto now = ScriptClock::now();
        if (now - logWindow >= std::chrono::seconds(1)) {
            logWindow = now;
            logMessages = 0;
        }
        if (logMessages == max_log_messages)
            return false;
        ++logMessages;
        std::string text(message);
        for (auto &character : text) {
            if (static_cast<unsigned char>(character) < 32 || character == '\x7f')
                character = ' ';
        }
        log(text);
        return true;
    }

    template <typename T> std::optional<T> setting(std::string_view key) const {
        const auto entry = settings.find(key);
        if (entry != settings.end()) {
            if (const auto *value = std::get_if<T>(&entry->second))
                return *value;
        }
        return std::nullopt;
    }

    struct Task {
        lua_State *thread = nullptr;
        int reference = LUA_NOREF;
        lua_Integer id = 0;
        double wake = 0;
    };
    std::array<Task, 16> tasks{};
    std::size_t cursor = 0;
    lua_Integer nextTask = 1;

    static int create_task(lua_State *lua) {
        auto &context = **static_cast<Context **>(lua_getextraspace(lua));
        const auto slot = std::ranges::find_if(context.tasks, [](const Task &item) { return !item.thread; });
        if (slot == context.tasks.end() || !lua_isfunction(lua, 1) ||
            context.nextTask == std::numeric_limits<lua_Integer>::max()) {
            lua_pushnil(lua);
            return 1;
        }
        auto *thread = lua_newthread(lua);
        const auto reference = luaL_ref(lua, LUA_REGISTRYINDEX);
        lua_pushvalue(lua, 1);
        lua_xmove(lua, thread, 1);
        *slot = Task{thread, reference, context.nextTask++, context.simulationTime};
        lua_pushinteger(lua, slot->id);
        return 1;
    }

    static int cancel_task(lua_State *lua) {
        auto &context = **static_cast<Context **>(lua_getextraspace(lua));
        const auto id = luaL_checkinteger(lua, 1);
        const auto task = std::ranges::find(context.tasks, id, &Task::id);
        const bool found = task != context.tasks.end() && task->thread && task->thread != lua;
        if (found) {
            luaL_unref(lua, LUA_REGISTRYINDEX, task->reference);
            *task = {};
        }
        lua_pushboolean(lua, found);
        return 1;
    }

    static int wait_task(lua_State *lua) {
        const auto seconds = luaL_checknumber(lua, 1);
        if (!lua_isyieldable(lua) || !std::isfinite(seconds) || seconds < 0 || seconds > 60)
            return luaL_error(lua, "threads.wait requires a running task and 0..60 seconds");
        lua_pushnumber(lua, seconds);
        return lua_yield(lua, 1);
    }

    void run_tasks() {
        const auto boundary = nextTask;
        unsigned resumed = 0;
        for (std::size_t n = 0; n < tasks.size() && resumed < 4; ++n) {
            if (ScriptClock::now() >= deadline)
                break;
            auto &task = tasks[cursor];
            cursor = (cursor + 1) % tasks.size();
            if (!task.thread || task.id >= boundary || task.wake > simulationTime + 1e-12)
                continue;
            ++resumed;
            auto *thread = task.thread;
            lua_sethook(thread, execution_hook, LUA_MASKCOUNT | (probe ? LUA_MASKLINE : 0), hook_spacing);
            int results = 0;
            const int status = lua_resume(thread, nullptr, 0, &results);
            lua_sethook(thread, nullptr, 0, 0);
            if (status == LUA_YIELD && results == 1) {
                task.wake = simulationTime + lua_tonumber(thread, -1);
                lua_pop(thread, 1);
            } else if (status == LUA_OK) {
                luaL_unref(vm.get(), LUA_REGISTRYINDEX, task.reference);
                task = {};
            } else {
                throw std::runtime_error(take_error(thread));
            }
        }
    }

    struct Timer {
        lua_Integer id;
        double remaining;
        sol::main_function callback;
    };

    std::optional<lua_Integer> schedule_timer(double seconds, sol::main_function callback) {
        if (!std::isfinite(seconds) || seconds < 0.01 || seconds > 60.0 ||
            timers.size() == max_timers || nextTimer == std::numeric_limits<lua_Integer>::max())
            return std::nullopt;
        const auto id = nextTimer++;
        timers.push_back({id, seconds, std::move(callback)});
        return id;
    }

    void advance_timers(double elapsedSeconds) {
        if (elapsedSeconds > std::numeric_limits<double>::max() - simulationTime)
            throw std::overflow_error("Script clock overflow");
        simulationTime += elapsedSeconds;
        for (auto &timer : timers)
            timer.remaining -= elapsedSeconds;
    }

    void run_due_timers() {
        for (std::size_t i = 0; i < max_due_timers && ScriptClock::now() < deadline; ++i) {
            const auto timer = std::ranges::min_element(timers, {}, &Timer::remaining);
            if (timer == timers.end() || timer->remaining > 1e-12)
                return;
            auto callback = std::move(timer->callback);
            timers.erase(timer);
            callback.push();
            call(0);
        }
    }

    struct OwnedEntity {
        lua_Integer handle = 0;
        EntityId id = 0;
    };
    natives::Access nativeAccess{};
    natives::Registry registry = natives::catalog([this](double handle) {
        return handle >= 1 && handle <= 9007199254740991.0 && std::trunc(handle) == handle &&
               owned_position(static_cast<lua_Integer>(handle)).has_value();
    });
    IGameAdapter *world;
    const LogSink &log;
    const RequestSink &send;
    const NetworkSink &sendNetwork;
    const StorageSink &storage;
    const ResourceSettings settings;
    const ResourceFiles fileData;
    const ResourceBudget budget;
    const PlayerRoster *currentRoster = nullptr;
    std::span<const PlayerSession> sessions{};
    std::uint64_t rosterRevision = 0;
    std::uint64_t deliveredRevision = 0;
    ScriptClock::time_point logWindow{};
    unsigned logMessages = 0;
    std::size_t allocated = 0, peakAllocated = 0;
    std::unique_ptr<lua_State, LuaCloser> vm;
    // All sol references must be destroyed before the owning VM closes.
    std::vector<Handler> handlers;
    double simulationTime = 0;
    struct Request {
        std::uint64_t id;
        std::string target, name;
        sol::main_function handler;
        bool queued = false;
    };
    std::uint64_t nextRequest = 1;
    std::vector<Request> requests;
    std::vector<Timer> timers;
    std::deque<ScriptEvent> pendingEvents;
    TopicSet networkTopics, commandTopics, exportTopics;
    std::size_t readyEvents = 0;
    std::array<OwnedEntity, 4> owned{};
    lua_Integer nextHandle = 1;
    lua_Integer nextTimer = 1;
    unsigned operations = 0;
    unsigned eventsSent = 0;
    unsigned hookCalls = 0;
    ScriptClock::time_point deadline{};
};

ScriptRuntime::ScriptRuntime(IGameAdapter &world, LogSink log, EventSink send)
    : ScriptRuntime(&world, std::move(log), std::move(send)) {}
ScriptRuntime::ScriptRuntime(IGameAdapter *world, LogSink log, EventSink send,
                             NetworkSink sendNetwork, StorageSink storage, RequestSink requests,
                             TransactionSink transactions)
    : world_(world), log_(std::move(log)), send_(std::move(requests)),
      sendNetwork_(std::move(sendNetwork)), storage_(std::move(storage)),
      transactions_(std::move(transactions)) {
    if (!send_ && send)
        send_ = [sink = std::move(send)](ScriptEventKind kind, std::string_view target,
                                         std::string_view name, std::optional<ResourceSetting> value,
                                         std::uint64_t request) {
            return request == 0 && sink(kind, target, name, std::move(value));
        };
}
ScriptRuntime::~ScriptRuntime() = default;

void ScriptRuntime::start(std::string_view source, ResourceSettings settings,
                          std::string_view sharedSource, ResourceFiles assets,
                          ScriptPermissions permissions, std::string uiOwner, ResourceBudget budget) {
    if (!budget.valid())
        throw std::invalid_argument("Invalid Lua resource budget");
    if (active())
        throw std::logic_error("Script already running");
    if (source.empty() || source.size() > max_script_bytes ||
        sharedSource.size() > max_script_bytes)
        throw std::invalid_argument("Each script must have 1..65536 bytes");
    auto staging =
        std::make_unique<Context>(world_, log_, send_, sendNetwork_, storage_, transactions_, std::move(settings),
                                  std::move(assets), budget, permissions.accounts);
    staging->probe = probe_;
    staging->nativeAccess = {permissions.world && world_,
                             world_ ? natives::Side::Server : natives::Side::Client};
    if (!world_ && !uiOwner.empty())
        staging->bind_interface(std::move(uiOwner));
    const auto hide = [&](const char *name) {
        lua_pushnil(staging->vm.get());
        lua_setglobal(staging->vm.get(), name);
    };
    if (!permissions.world)
        hide("world");
    if (!permissions.files)
        hide("files");
    if (!permissions.network)
        hide("net");
    if (!permissions.storage)
        hide("storage");
    const auto execute = [&](std::string_view code, const char *name) {
        if (luaL_loadbufferx(staging->vm.get(), code.data(), code.size(), name, "t") != LUA_OK)
            throw std::runtime_error(staging->take_error());
        staging->reset_budget();
        staging->call(0);
    };
    if (!sharedSource.empty())
        execute(sharedSource, "@shared");
    execute(source, "@resource");
    if (staging->get_callback("on_start")) {
        staging->reset_budget();
        staging->call(0);
    }
    context_ = std::move(staging);
}

void ScriptRuntime::tick(double elapsedSeconds, PlayerRoster roster) {
    if (!context_)
        return;
    if (!std::isfinite(elapsedSeconds) || elapsedSeconds < 0.0)
        throw std::invalid_argument("Invalid script tick duration");
    try {
        context_->currentRoster = &roster;
        context_->sessions = roster.sessions;
        context_->reset_budget();
        context_->advance_timers(elapsedSeconds);
        if (context_->rosterRevision != roster.revision) {
            context_->rosterRevision = roster.revision;
            if (context_->get_callback("on_players_changed")) {
                lua_pushinteger(context_->vm.get(),
                                static_cast<lua_Integer>(roster.sessions.size()));
                context_->call(1);
            }
        }
        if (context_->get_callback("on_tick")) {
            lua_pushnumber(context_->vm.get(), elapsedSeconds);
            context_->call(1);
        }
        context_->run_due_timers();
        context_->run_tasks();
        context_->deliver_player_changes(roster);
        context_->deliver_events();
        context_->flush_state();
        context_->currentRoster = nullptr;
        context_->sessions = {};
    } catch (...) {
        stop();
        throw;
    }
}

UiReply ScriptRuntime::ui_request(std::string_view topic, const ResourceSetting &value) {
    UiReply reply;
    if (!context_ || !context_->uiTopics.contains(topic) || !valid_resource_event_value(value)) {
        reply.error = "topic_denied";
        return reply;
    }
    auto &ctx = *context_;
    const auto queued = ctx.uiMessages.size();
    try {
        ctx.reset_budget();
        reply.result = ctx.dispatch("on_nui_message", ctx.uiOwner, topic, &value, true, 1);
        reply.messages.swap(ctx.uiMessages);
        if (!reply.result)
            reply.error = "no_result";
    } catch (const std::exception &) {
        ctx.uiMessages.resize(queued);
        reply.error = "callback_failed";
    }
    return reply;
}

bool ScriptRuntime::enqueue_event(ScriptEvent event) {
    return context_ && context_->enqueue(std::move(event));
}

void ScriptRuntime::discard_sender(std::string_view name) {
    if (!context_)
        return;
    std::size_t position = 0;
    const auto ready = context_->readyEvents;
    std::erase_if(context_->pendingEvents, [&](const ScriptEvent &event) {
        const bool drop = event.sender == name;
        if (position++ < ready && drop)
            --context_->readyEvents;
        return drop;
    });
}

void ScriptRuntime::begin_event_batch() {
    if (context_)
        context_->readyEvents = context_->pendingEvents.size();
}

void ScriptRuntime::stop() noexcept {
    if (context_)
        stoppedPeakBytes_ = context_->peakAllocated;
    context_.reset();
}
bool ScriptRuntime::active() const noexcept { return context_ != nullptr; }
ScriptHeapUsage ScriptRuntime::heap_usage() const noexcept {
    if (context_)
        return {context_->allocated, context_->peakAllocated};
    return {0, stoppedPeakBytes_};
}

void validate_script_source(std::string_view source, std::string_view label) {
    if (source.empty() || source.size() > max_script_bytes)
        throw std::invalid_argument("Invalid script size");
    std::unique_ptr<lua_State, LuaCloser> parser(luaL_newstate());
    if (!parser)
        throw std::bad_alloc();
    const std::string chunk(label);
    if (luaL_loadbufferx(parser.get(), source.data(), source.size(), chunk.c_str(), "t") != LUA_OK) {
        const auto *message = lua_tostring(parser.get(), -1);
        throw std::runtime_error(message ? message : "Lua validation failed");
    }
}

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
