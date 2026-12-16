// ROCLIC
#pragma once
#include <algorithm>
#include <ostream>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace vimp::sdk {
struct LuaToken {
    std::string_view text;
    std::size_t line;
};

inline bool lua_letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

// Preserve line numbers without evaluating a chunk or matching calls inside strings.
inline std::vector<LuaToken> lua_tokens(std::string_view code) {
    std::vector<LuaToken> tokens;
    std::size_t line = 1;
    const auto skip = [&](std::size_t n) {
        n = std::min(n, code.size());
        for (std::size_t i = 0; i < n; ++i)
            if (code[i] == '\n' || (code[i] == '\r' && !code.substr(i).starts_with("\r\n")))
                ++line;
        code.remove_prefix(n);
    };
    while (!code.empty()) {
        if (std::string_view(" \t\v\f\r\n").find(code.front()) != std::string_view::npos) {
            skip(1);
            continue;
        }
        const bool comment = code.starts_with("--");
        if (comment)
            skip(2);
        if (code.starts_with('[')) {
            const auto i = code.find_first_not_of('=', 1);
            if (i != code.npos && code[i] == '[') {
                const auto end = "]" + std::string(i - 1, '=') + "]";
                const auto pos = code.find(end, i + 1);
                if (!comment)
                    tokens.push_back({"<string>", line});
                skip(pos == code.npos ? pos : pos + end.size());
                continue;
            }
        }
        if (comment) {
            skip(code.find_first_of("\r\n"));
            continue;
        }
        const char c = code.front();
        std::size_t n = 1;
        if (c == '\'' || c == '"') {
            while (n < code.size()) {
                const auto next = code[n++];
                if (next == c)
                    break;
                if (next == '\\' && n < code.size())
                    ++n;
            }
            tokens.push_back({"<string>", line});
        } else {
            if (lua_letter(c))
                while (n < code.size() && (lua_letter(code[n]) ||
                       (code[n] >= '0' && code[n] <= '9')))
                    ++n;
            tokens.push_back({code.substr(0, n), line});
        }
        skip(n);
    }
    return tokens;
}

// ROCLIC
inline bool analyze_lua(std::string_view code, std::string_view resource, std::string_view file,
                        std::ostream &report) {
    bool permitted = true;
    const auto tokens = lua_tokens(code);
    std::set<std::string_view> shadowed;
    std::set<std::string> seen;
    for (std::size_t i = 0; i + 1 < tokens.size(); ++i) {
        const auto &token = tokens[i];
        if (!lua_letter(token.text.front()))
            continue;
        const auto previous = i ? tokens[i - 1].text : std::string_view{};
        if (previous == "function" || previous == "local" || tokens[i + 1].text == "=") {
            shadowed.insert(token.text);
            continue;
        }
        if (previous == "." || previous == ":" || shadowed.contains(token.text))
            continue;
        std::string name(token.text);
        auto pos = i + 1;
        while (pos + 1 < tokens.size() && tokens[pos].text == "." && name.size() < 80) {
            name += ".";
            name += tokens[pos + 1].text;
            pos += 2;
        }
        if (pos >= tokens.size() || tokens[pos].text != "(" || !seen.insert(name).second)
            continue;
        const auto finding = [&](std::string_view category, std::string_view note) {
            report << '[' << category << "] " << file << ':' << token.line << ' ' << name
                   << " - " << note << '\n';
            if (category == "SUPPORTED")
                return;
            report << "[CHANGE] " << resource << '/' << file << ':' << token.line << ' ';
            if (category == "SECURITY") {
                permitted = false;
                report << "remove privileged access or use a permission-checked host operation";
            } else if (category == "INCOMPATIBLE") {
                permitted = false;
                report << "replace " << name << " with " << note;
            } else if (category == "ADAPTER")
                report << "isolate " << name << " behind an adapter before enabling the resource";
            else if (name == "RegisterCommand")
                report << "route restricted commands through authorized host operations";
            else if (name.starts_with("GetConvar"))
                report << "supply typed defaults in resourceSettings";
            else if (name == "print")
                report << "format one message within the console quota";
            else if (name.ends_with("Callback"))
                report << "declare the provider dependency and check reply status";
            else
                report << "use a valid topic and one bounded scalar argument";
            report << '\n';
        };
        if (name == "CreateThread" || name == "Citizen.CreateThread")
            finding("SUPPORTED", "cooperative task via threads.create");
        else if (name == "Wait" || name == "Citizen.Wait")
            finding("SUPPORTED", "milliseconds in a cooperative task");
        else if (name == "SetTimeout" || name == "Citizen.SetTimeout")
            finding("SUPPORTED", "one-shot timer in milliseconds");
        else if (name == "math.floor" || name == "math.ceil" || name == "math.abs")
            finding("SUPPORTED", "Lua math library");
        else if (name == "RegisterCommand")
            finding("PARTIAL", "local commands only, restricted registration rejected");
        else if (name == "TriggerEvent" || name == "TriggerServerEvent" ||
                 name == "TriggerClientEvent")
            finding("PARTIAL", "one scalar payload, deferred delivery, no broadcast");
        else if (name == "RegisterNetEvent" || name == "AddEventHandler" ||
                 name == "RegisterServerEvent")
            finding("PARTIAL", "VIMP topic names, one value and decimal network source");
        else if (name == "RegisterCallback" || name == "TriggerCallback")
            finding("PARTIAL", "direct dependencies only, asynchronous scalar result");
        else if (name == "GetConvar" || name == "GetConvarInt" || name == "GetConvarBool")
            finding("PARTIAL", "typed settings of the current resource only");
        else if (name == "print")
            finding("PARTIAL", "one text value, rate limited");
        else if (name == "PlayerPedId" || name == "GetPlayerPed" ||
                 name == "GetEntityCoords" || name == "SetEntityCoords" ||
                 name == "DoesEntityExist" || name == "GetEntityModel" ||
                 name == "CreateVehicle" || name == "DeleteEntity" ||
                 name == "RequestModel" || name == "HasModelLoaded" ||
                 name == "GetVehiclePedIsIn" || name == "TaskPlayAnim" ||
                 name == "Citizen.InvokeNative" || name == "InvokeNative")
            finding("ADAPTER", "requires a game adapter and verified entity or model bindings");
        else if (name == "load" || name == "dofile" || name == "loadfile" ||
                 name == "loadstring" || name.starts_with("io.") || name.starts_with("os.") ||
                 name.starts_with("debug.") || name.starts_with("package.") ||
                 name == "PerformHttpRequest" || name == "ExecuteCommand" ||
                 name == "SaveResourceFile")
            finding("SECURITY", "privileged operation unavailable in the resource sandbox");
        else if (name == "Citizen.Await" || name == "promise.new")
            finding("INCOMPATIBLE", "asynchronous callbacks without blocking the VM");
        else if (name == "require" || name == "module")
            finding("INCOMPATIBLE", "explicit shared scripts or a resource dependency");
        else if (name == "TriggerLatentServerEvent" || name == "TriggerLatentClientEvent")
            finding("INCOMPATIBLE", "bounded events with an explicit rate policy");
        else if (name == "RegisterNUICallback" || name == "SendNUIMessage" || name == "SetNuiFocus")
            finding("INCOMPATIBLE", "an explicit VIMP interface bridge binding");
    }
    return permitted;
}
} // namespace vimp::sdk
// ROCLIC
