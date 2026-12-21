# ROCLIC
"""Bounded filtering of an already public, stable snapshot."""
import re
from urllib.parse import parse_qsl


def query_servers(query, entries):
    if len(query) > 512 or re.search(r"%(?![0-9A-Fa-f]{2})", query):
        raise ValueError("Invalid query")
    pairs = parse_qsl(query, keep_blank_values=True, strict_parsing=True,
                      errors="strict", max_num_fields=8)
    params = dict(pairs)
    if len(params) != len(pairs) or set(params) - {
        "q", "limit", "offset", "tag", "language", "region", "category", "occupancy"
    }:
        raise ValueError("Unknown or duplicate parameter")
    for key, pattern in (("language", "es|en|fr|de|pt"), ("category", "rp|racing|sandbox"),
                         ("tag", "[a-z0-9][a-z0-9-]{0,19}"), ("region", "[A-Z]{2}"),
                         ("occupancy", "open|populated|both"), ("limit", "[1-9][0-9]{0,2}"),
                         ("offset", "0|[1-9][0-9]{0,2}")):
        if key in params and not re.fullmatch(pattern, params[key]):
            raise ValueError("Invalid filter")
    offset, limit = int(params.get("offset", 0)), int(params.get("limit", 500))
    term = params.get("q", "")
    if (limit > 500 or offset > 500 or len(term) > 80 or
            ("q" in params and (not term.strip() or not term.isprintable()))):
        raise ValueError("Invalid page or search term")
    # ROCLIC
    terms = term.casefold().split()
    occupancy = params.get("occupancy")
    matches = []
    for entry in entries:
        if any(key in params and entry.get(key) != params[key]
               for key in ("region", "language", "category")):
            continue
        tags = entry.get("tags", ())
        if "tag" in params and params["tag"] not in tags:
            continue
        if occupancy in ("both", "open") and entry["players"] >= entry["capacity"]:
            continue
        if occupancy in ("both", "populated") and not entry["players"]:
            continue
        if terms:
            text = " ".join([entry["id"], entry["name"], f'{entry["host"]}:{entry["port"]}',
                             *tags]).casefold()
            if not all(word in text for word in terms):
                continue
        matches.append(entry)
    return {"servers": matches[offset:offset + limit], "offset": offset,
            "limit": limit, "total": len(matches)}
# ROCLIC
