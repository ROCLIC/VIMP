// ROCLIC
#pragma once

#include <algorithm>
#include <array>
#include <iostream>
#include <lua.hpp>
#include <nlohmann/json.hpp>

namespace vimp::sdk {
// Interactive inspection stays on the local tool's standard streams.
class Debugger {
    int line_;
    bool step_{}, hit_{};

    static void inspect(lua_State *vm, lua_Debug *location) {
        nlohmann::json values = nlohmann::json::object();
        for (int i = 1; i <= 32; ++i) {
            const char *name = lua_getlocal(vm, location, i);
            if (!name)
                break;
            if (*name != '(') {
                auto &item = values[std::string(name).substr(0, 64)];
                switch (lua_type(vm, -1)) {
                case LUA_TBOOLEAN: item = lua_toboolean(vm, -1) != 0; break;
                case LUA_TNUMBER:
                    if (lua_isinteger(vm, -1))
                        item = lua_tointeger(vm, -1);
                    else
                        item = lua_tonumber(vm, -1);
                    break;
                case LUA_TSTRING: {
                    std::size_t size{};
                    const auto *text = lua_tolstring(vm, -1, &size);
                    item = std::string(text, std::min<std::size_t>(size, 128));
                    break;
                }
                default: item = luaL_typename(vm, -1); break;
                }
            }
            lua_pop(vm, 1);
        }
        std::cout << values.dump(-1, ' ', true, nlohmann::json::error_handler_t::replace) << std::endl;
    }

    // ROCLIC
  public:
    explicit Debugger(int line) : line_(line) {}
    bool hit() const { return hit_; }
    void visit(lua_State *vm, lua_Debug *location) {
        if (!step_ && (hit_ || location->currentline != line_))
            return;
        if (!lua_getinfo(vm, "S", location) || std::string_view(location->source) != "@resource")
            return;
        hit_ = true;
        std::cout << "Paused at " << location->currentline << " [locals, step, continue]" << std::endl;
        std::array<char, 64> input{};
        while (std::cin.getline(input.data(), input.size())) {
            const std::string_view action(input.data());
            if (action == "locals")
                inspect(vm, location);
            else if (action == "step" || action == "continue") {
                step_ = action == "step";
                return;
            } else
                std::cout << "Expected locals, step or continue" << std::endl;
        }
        step_ = false;
    }
};
} // namespace vimp::sdk
// ROCLIC
