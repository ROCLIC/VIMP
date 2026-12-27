# ROCLIC
"""Regenerate the SDK reference from checked bindings and the installed native catalog."""
import argparse
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SPEC = """world.spawn_object x:number y:number z:number;integer?;Crea un objeto propio y devuelve su identificador;0, 0, 1
world.spawn_vehicle x:number y:number z:number;integer?;Crea un vehículo propio;1, 0, 1
world.owner handle:integer;string?;Consulta la sesión propietaria;1
world.exists handle:integer;boolean;Comprueba la existencia del objeto;1
world.get_position handle:integer;number?,number?,number?;Devuelve coordenadas x, y, z;1
world.set_position handle:integer x:number y:number z:number;boolean;Mueve un objeto propio;1, 0, 1, 2
world.remove handle:integer;boolean;Retira la entidad propia;1
native.call id:integer major:integer minor:integer ...:VimpValue;VimpValue?,string?;Invoca una función versionada y devuelve valor o error;2, 1, 1, 3, 4
records.pack ...:string|integer;string?;Codifica hasta 24 campos en 128 bytes;"item", 1
records.unpack bytes:string;string|integer...;Recupera los campos o devuelve cero resultados;records.pack("item", 1)
players.count;integer;Cuenta las sesiones disponibles;
players.get index:integer;string?,string?;Busca identificador y nombre desde el índice 1;1
players.name peer:string;string?;Lee el nombre de una sesión;"1"
players.account peer:string;integer?;Con permiso accounts devuelve el identificador vinculado por el servidor o nil si no hay cuenta verificada;"1"
players.ping peer:string;number?;Consulta el tiempo de ida y vuelta en ms;"1"
files.read name:string;string?;Lee un archivo declarado en el manifiesto;"menu.txt"
console.info message:string;boolean;Escribe en el registro dentro de la cuota;"ready"
settings.number key:string;number?;Lee un ajuste numérico;"speed"
settings.flag key:string;boolean?;Lee un ajuste lógico;"active"
settings.text key:string;string?;Lee un ajuste de texto;"title"
threads.create callback:function;integer?;Crea una tarea cooperativa;function() threads.wait(0) end
threads.wait seconds:number;void;Suspende la tarea actual entre 0 y 60 segundos;0.1
threads.cancel id:integer;boolean;Cancela la tarea indicada;1
timers.now;number;Devuelve el reloj simulado en segundos;
timers.after seconds:number callback:function;integer?;Programa una función y devuelve el identificador;1, function() console.info("timer") end
timers.cancel id:integer;boolean;Cancela un temporizador pendiente;1
events.add name:string handler:function;integer?;Registra una función para el evento;"ready", function() end
events.remove id:integer;boolean;Retira un manejador;1
events.trigger name:string value:VimpValue;boolean;Encola un evento local;"ready", true
events.emit target:string name:string value:VimpValue;boolean;Envía un evento a una dependencia;"base", "ready", true
commands.listen name:string;boolean;Declara una orden local;"ping"
commands.printable value:VimpValue;boolean;Comprueba texto ASCII imprimible no vacío dentro del límite de un evento;"select 1"
commands.arguments text:string;string[];Separa palabras del argumento;"a b"
commands.run name:string text:string;boolean;Encola una orden registrada;"ping", "hello"
callbacks.call target:string name:string value:VimpValue handler:function;boolean;Solicita un export y recibe origen, estado y valor;"base", "score", 1, function(source, status, value) end
exports.provide name:string;boolean;Publica una operación atendida por on_export;"score"
exports.declare name:string fn:function;void;Valida fn y registra el nombre. on_export debe llamar a la función;"score", score
exports.call target:string name:string value:VimpValue;boolean;Solicita un export de una dependencia;"base", "score", 1
storage.get key:string;string?;Solicita una lectura y devuelve el identificador de petición;"score"
storage.put key:string value:VimpValue;string?;Solicita una escritura y devuelve el identificador de petición;"score", 1
storage.commit_checked changes:table;string?;Valida hasta seis registros de texto y confirma el lote o devuelve conflict sin escribir;{{key="wallet", before=false, after="initial"}}
storage.put_pair first:string a:VimpValue second:string b:VimpValue;string?;Encola dos escrituras atómicas del recurso y devuelve un solo identificador;"left", 1, "right", 2
storage.erase key:string;string?;Solicita borrar una clave y devuelve el identificador de petición;"score"
state.get key:string;VimpValue?;Lee el estado local del recurso;"mode"
state.set key:string value:VimpValue;boolean;Publica el valor para las sesiones suscritas;"mode", "day"
state.subscribe peer:string key:string;boolean;Suscribe a una sesión al estado;"1", "mode"
state.unsubscribe peer:string key:string;boolean;Retira la suscripción de una sesión;"1", "mode"
state.view read:function write:function;table;Crea una vista con métodos de lectura y escritura;function() return 1 end, function() end
net.listen topic:string;boolean;Registra un tema entrante;"hello"
net.send peer:string topic:string value:VimpValue;boolean;Envía un valor al destino autorizado;"0", "hello", true
nui.listen topic:string;boolean;Registra un tema de interfaz;"menu"
nui.send topic:string value:VimpValue;boolean;Añade un mensaje a la respuesta de interfaz;"menu", true
on_start;void;Se ejecuta al cargar el recurso;
on_tick dt:number;void;Recibe el tiempo transcurrido en segundos;
on_players_changed count:integer;void;Recibe el tamaño de la lista actual;
on_player_joined peer:string name:string;void;Notifica la entrada de una sesión;
on_player_left peer:string name:string;void;Notifica la salida de una sesión;
on_command name:string text:string;void;Atiende una orden registrada;
on_resource_event sender:string topic:string value:VimpValue;void;Atiende un evento de recurso;
on_network_event peer:string topic:string value:VimpValue;void;Atiende un evento autorizado de red;
on_export sender:string name:string value:VimpValue;VimpValue?;Procesa una llamada de export;
on_export_result sender:string name:string value:VimpValue?;void;Recibe la respuesta de un export;
on_storage_result id:string status:string value:VimpValue? diagnostic:string?;void;Recibe el resultado de persistencia;
on_nui_message owner:string topic:string value:VimpValue;VimpValue?;Responde a la interfaz;"""


def symbols():
    source = (ROOT / "engine/scripting/script_runtime.cpp").read_text(encoding="utf8")
    found = set(re.findall(r'"(on_[a-z_]+)"', source))
    pattern = (r'(\w+) = lua.create_named_table\("(\w+)"\)|'
               r'(\w+)\.set_function\(\s*"(\w+)"|'
               r'lua_setfield\(vm.get\(\), -2, "(\w+)"\)|lua_setglobal\(vm.get\(\), "(\w+)"\)')
    groups, methods = {}, []
    for var, table, owner, name, field, group in re.findall(pattern, source):
        if var:
            groups[var] = table
        elif owner:
            found.add(groups[owner] + "." + name)
        elif field:
            methods.append(field)
        else:
            found.update(group + "." + m for m in methods)
            methods.clear()
    return found


def catalog():
    result = []
    for line in SPEC.splitlines():
        signature, returns, description, example = line.split(";")
        name, *params = signature.split()
        args = [p.split(":")[0] for p in params]
        callback = name.startswith("on_")
        side = "ambos"
        if name.startswith(("players.account", "world.", "storage.", "on_storage", "state.set", "state.subscribe", "state.unsubscribe")):
            side = "servidor"
        if name.startswith(("nui.", "on_nui")):
            side = "cliente con interfaz"
        call = name + "(" + ", ".join(args) + ")"
        sample = "function " + call + " end" if callback else name + "(" + example + ")"
        if name == "exports.declare":
            sample = ('local function score() return 1 end\n' + sample +
                      '\nfunction on_export(sender, name, value)\n'
                      '    if name == "score" then return score() end\nend')
        result.append(dict(name=name, params=params, returns=returns, side=side, call=call,
                           description=description, example=sample))
    names = {item["name"] for item in result}
    diff = names ^ symbols()
    if diff or len(names) != len(result):
        raise ValueError(f"Lua API drift or duplicate entries: {sorted(diff)}")
    return result


# ROCLIC
def generate(tool, output, check):
    entries = catalog()
    version = subprocess.check_output([tool, "--version"], text=True).strip()
    natives = json.loads(subprocess.check_output([tool, "natives"]))
    def save(file, lines):
        path = output / file
        data = "\n".join(lines) + "\n"
        if check:
            if path.read_text(encoding="utf8") != data:
                raise ValueError("Outdated " + file)
        else:
            path.parent.mkdir(exist_ok=True, parents=True)
            path.write_text(data, encoding="utf8", newline="\n")

    save("sdk/editor/api.js", ["// ROCLIC", '"use strict";', "// ROCLIC",
        "const vimpAPI = " + json.dumps(entries, ensure_ascii=False, indent=2) + ";", "// ROCLIC"])
    lua = ["-- ROCLIC", "---@meta", "---" + version,
           "---@alias VimpValue string|number|boolean", ""]
    docs = ["# Referencia Lua · " + version, "",
            "Generada con `python scripts/lua_reference.py --tool ruta_al_ejecutable`. "
            "Añade `--check` para comparar con los archivos publicados.", "",
            "`VimpValue` admite texto, número finito o booleano. El signo ? admite nil. "
            "Los tiempos se expresan en segundos salvo indicación expresa. Las funciones que devuelven "
            "booleano pueden rechazar la operación. Las capacidades world, storage, files, network y accounts "
            "dependen del manifiesto y del anfitrión. El destino de red 0 identifica al servidor desde el cliente. "
            "Los ejemplos son fragmentos y requieren su contexto, claves, sesiones y dependencias.", ""]
    tables = set()
    for i, item in enumerate(entries):
        if i == len(entries) // 2:
            lua.append("-- ROCLIC")
        name = item["name"]
        group = name.partition(".")[0]
        if "." in name and group not in tables:
            tables.add(group)
            lua.append(group + " = {}")
        lua.append("---" + item["description"] + " · " + item["side"])
        for param in item["params"]:
            lua.append("---@param " + param.replace(":", " ", 1))
        if item["returns"] != "void":
            lua.append("---@return " + item["returns"])
        lua.extend(["function " + item["call"] + " end", ""])
        docs.extend(["### `" + name + "` · " + item["side"], "", item["description"] + ".", "",
                     "`" + name + "(" + ", ".join(item["params"]) + ") → " + item["returns"] + "`",
                     "", "```lua", item["example"], "```", ""])
    save("sdk/types/vimp.lua", lua + ["-- ROCLIC"])
    docs.extend(["## Natives", "", "El segundo retorno de `native.call` identifica el error en caso de fallo. "
                 "El identificador 3 necesita un objeto propio válido. Las versiones indican la revisión publicada.", ""])
    examples = {1: [], 2: ["3", "4"], 3: ["handle"]}
    for native in natives:
        ident = native["id"]
        args = [str(ident), str(native["major"]), str(native["minor"])] + examples[ident]
        docs.extend(["### " + native["name"], "", "`(" + ", ".join(native["arguments"]) + ") → " +
                     native["returns"] + "` · " + native["context"] + " · " + native["permission"],
                     "", "```lua", "local value, failure = native.call(" + ", ".join(args) + ")", "```", ""])
    save("docs/LUA_API.md", docs[:-1])
    print(version, len(entries), "Lua symbols,", len(natives), "natives")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    generate(args.tool, args.output, args.check)
# ROCLIC
