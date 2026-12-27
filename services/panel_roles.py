# ROCLIC
"""Server-side allowlists for operator roles and individual grants."""
from contextlib import closing
from directory_store import DirectoryConflict

WRITES = {
    "audit/search": "audit",
    "enroll": "directory", "edit": "directory", "rotate": "directory", "remove": "directory",
    "managed/action": "process", "managed/schedule": "process", "managed/config": "config",
    "managed/backup": "config", "managed/threshold": "config",
    "managed/resource": "resources", "managed/command": "console", "managed/kick": "kick",
    "managed/moderate": "moderate", "managed/invite": "invite", "permissions": "roles",
}
CAPABILITIES = frozenset(WRITES.values()) | {"audit", "logs"}
ROLES = {"admin": CAPABILITIES, "viewer": frozenset(),
         "moderator": frozenset({"kick", "moderate", "invite"}),
         "operator": frozenset({"process", "resources", "logs"})}


class Access:
    def __init__(self, store):
        self.store = store
        with closing(store.connect()) as db, db:
            db.execute("""CREATE TABLE IF NOT EXISTS operator_rules(
                       name TEXT NOT NULL REFERENCES operators(name) ON DELETE CASCADE,
                       capability TEXT NOT NULL, allowed INTEGER NOT NULL CHECK(allowed IN (0,1)),
                       PRIMARY KEY(name,capability))""")

    @staticmethod
    def _rights(db, name):
        row = db.execute("SELECT role FROM operator_roles WHERE name=?", (name,)).fetchone()
        role = row[0] if row else "viewer"
        rights = set(ROLES.get(role, ()))
        for key, allowed in db.execute("SELECT capability,allowed FROM operator_rules WHERE name=?", (name,)):
            if key in CAPABILITIES and key != "roles":
                (rights.add if allowed else rights.discard)(key)
        return {"name": name, "role": role, "rights": sorted(rights)}

    def rights(self, name):
        with closing(self.store.connect()) as db:
            db.execute("BEGIN")
            return self._rights(db, name)

    def operators(self):
        with closing(self.store.connect()) as db:
            db.execute("BEGIN")
            return {"operators": [self._rights(db, row[0]) for row in
                                  db.execute("SELECT name FROM operators ORDER BY name")],
                    "roles": list(ROLES), "capabilities": sorted(CAPABILITIES - {"roles"})}

    # ROCLIC
    def assign(self, actor, body):
        name = body.get("name")
        if not isinstance(name, str) or name == actor:
            raise ValueError("Select another operator")
        with closing(self.store.connect()) as db, db:
            db.execute("BEGIN IMMEDIATE")
            if "roles" not in self._rights(db, actor)["rights"]:
                raise DirectoryConflict("Access changed")
            if not db.execute("SELECT 1 FROM operators WHERE name=?", (name,)).fetchone():
                raise KeyError(name)
            if set(body) == {"name", "role"}:
                role = body["role"]
                if not isinstance(role, str) or role not in ROLES:
                    raise ValueError("Invalid role")
                db.execute("UPDATE operator_roles SET role=? WHERE name=?", (role, name))
                db.execute("DELETE FROM operator_rules WHERE name=?", (name,))
                action = "role_" + role
            elif set(body) == {"name", "capability", "allowed"}:
                key, allowed = body["capability"], body["allowed"]
                if (not isinstance(key, str) or key not in CAPABILITIES - {"roles"}
                        or type(allowed) is not bool):
                    raise ValueError("Invalid permission")
                db.execute("INSERT OR REPLACE INTO operator_rules VALUES(?,?,?)", (name, key, allowed))
                action = ("grant_" if allowed else "revoke_") + key
            else:
                raise ValueError("Invalid assignment")
            self.store._record(db, actor, action, name)
            return self._rights(db, name)
# ROCLIC
