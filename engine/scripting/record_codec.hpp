// ROCLIC
#pragma once
#include <array>
#include <charconv>
#include <cstring>
#include <sol/sol.hpp>

namespace vimp::records {
inline constexpr int max_fields = 24;
inline constexpr std::size_t max_bytes = 128;

// Version, then length-prefixed byte strings or canonical decimal integers.
inline int pack(lua_State *state) {
    const int count = lua_gettop(state);
    if (count < 1 || count > max_fields)
        return 0;
    std::array<char, max_bytes> data{'1'};
    std::size_t pos = 1;
    for (int i = 1; i <= count; ++i) {
        if (pos + 2 > data.size())
            return 0;
        const bool integer = lua_isinteger(state, i);
        data[pos++] = integer ? 'i' : 's';
        const auto length = pos++;
        if (integer) {
            const auto result = std::to_chars(data.data() + pos, data.data() + data.size(),
                                              lua_tointeger(state, i));
            if (result.ec != std::errc{})
                return 0;
            pos = static_cast<std::size_t>(result.ptr - data.data());
        } else {
            if (lua_type(state, i) != LUA_TSTRING)
                return 0;
            std::size_t size = 0;
            const char *bytes = lua_tolstring(state, i, &size);
            if (size > data.size() - pos)
                return 0;
            std::memcpy(data.data() + pos, bytes, size);
            pos += size;
        }
        data[length] = static_cast<char>(pos - length - 1);
    }
    lua_pushlstring(state, data.data(), pos);
    return 1;
}

// ROCLIC
inline int unpack(lua_State *state) {
    if (lua_gettop(state) != 1 || lua_type(state, 1) != LUA_TSTRING ||
        !lua_checkstack(state, max_fields))
        return 0;
    std::size_t size = 0;
    const char *bytes = lua_tolstring(state, 1, &size);
    if (size < 3 || size > max_bytes || bytes[0] != '1')
        return 0;
    std::size_t pos = 1;
    while (pos < size) {
        if (size - pos < 2 || lua_gettop(state) > max_fields)
            return 0;
        const char type = bytes[pos++];
        const auto length = static_cast<unsigned char>(bytes[pos++]);
        if (length > size - pos)
            return 0;
        const auto *first = bytes + pos;
        pos += length;
        if (type == 's') {
            lua_pushlstring(state, first, length);
        } else if (type == 'i') {
            lua_Integer value = 0;
            const auto result = std::from_chars(first, bytes + pos, value);
            if (result.ec != std::errc{} || result.ptr != bytes + pos ||
                (length > 1 && *first == '0') || (*first == '-' && first[1] == '0'))
                return 0;
            lua_pushinteger(state, value);
        } else {
            return 0;
        }
    }
    return lua_gettop(state) - 1;
}
} // namespace vimp::records
// ROCLIC
