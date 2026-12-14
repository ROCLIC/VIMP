# ROCLIC
"""Validate the VIMP block ledgers and check whether a block can close."""

import argparse
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import unquote, urlsplit


STATES = frozenset(("PENDING", "IN_PROGRESS", "IMPLEMENTED", "TESTING", "FAILED", "BLOCKED", "VERIFIED"))
# Each row fixes the requirement IDs allocated to the five original sections of one block.
REQUIREMENT_COUNTS = (
    (4, 7, 8, 23, 18),
    (24, 33, 40, 31, 50),
    (31, 24, 15, 30, 18),
    (29, 20, 28, 29, 20),
    (21, 19, 14, 22, 29),
    (18, 18, 20, 25, 23),
    (22, 11, 25, 17, 19),
)
GATE_IDS = tuple(f"G{number:02}" for number in range(1, 13))
ROW_START = re.compile(r"^\|\s*(?:S\d|G\d)")
LINK = re.compile(r"\[[^\]\n]+\]\(([^ )]+)\)")
HEADING = re.compile(r"^#{1,6}\s+(.+)$", re.MULTILINE)
REVIEW = re.compile(r"^\*\*Auditoría independiente bloque (\d{2})\*\* `APPROVED` `([a-f0-9]{40})`$",
                    re.MULTILINE)
REVISION = re.compile(r"`([a-f0-9]{40})`")
ACTIVE = re.compile(r"^\*\*Bloque activo\*\* (\d+)$", re.MULTILINE)
RESULT = re.compile(r"^\*\*Resultado del bloque activo\*\* `([^`]+)`", re.MULTILINE)
INCOMPLETE = "BLOCK INCOMPLETE"
COMPLETED = "BLOCK COMPLETED — 100% VERIFIED"


@dataclass(frozen=True)
class Block:
    number: int
    requirements: dict[str, str]
    gates: dict[str, str]

    def blockers(self):
        open_requirements = [key for key, state in self.requirements.items() if state != "VERIFIED"]
        open_gates = [key for key in GATE_IDS if self.gates.get(key) != "VERIFIED"]
        return open_requirements + open_gates


def requirement_ids(block):
    return tuple(
        f"S{section:02}-{ordinal:02}"
        for section, count in enumerate(REQUIREMENT_COUNTS[block - 1], start=5 * (block - 1) + 1)
        for ordinal in range(1, count + 1)
    )


def has_evidence(detail, checklist, root):
    for target in LINK.findall(detail):
        url = urlsplit(target)
        if url.scheme == "https" and url.netloc and url.path not in {"", "/"}:
            return True
        if url.scheme or url.netloc or url.query or not url.path:
            continue
        evidence = (checklist.parent / unquote(url.path)).resolve()
        if not evidence.is_relative_to(root) or not evidence.is_file() or evidence == checklist:
            continue
        if not url.fragment or evidence.suffix.lower() != ".md":
            return True
        headings = HEADING.findall(evidence.read_text(encoding="utf-8"))
        anchors = (re.sub(r"[^\w -]", "", heading.lower()).replace(" ", "-") for heading in headings)
        if unquote(url.fragment) in anchors:
            return True
    return False


def check_independent_audit(root, number, active, detail, location):
    report = root / "docs" / "VERIFICATION_REPORT.md"
    approvals = [revision for block, revision in REVIEW.findall(report.read_text(encoding="utf-8"))
                 if int(block) == number]
    links = (urlsplit(target) for target in LINK.findall(detail))
    links_to_report = any(not link.scheme and not link.netloc and bool(link.fragment)
                          and (report.parent / unquote(link.path)).resolve() == report
                          for link in links)
    if len(approvals) != 1 or approvals != REVISION.findall(detail) or not links_to_report:
        raise ValueError(f"{location}: the independent audit requires an approved report for the same revision")

    revision = approvals[0]
    history = subprocess.run(["git", "merge-base", "--is-ancestor", revision, "HEAD"],
                             cwd=root, capture_output=True)
    if history.returncode != 0:
        raise ValueError(f"{location}: the approved revision must be in the Git history")
    if number == active:
        source_scope = (".", ":(exclude)docs/**")
        changed = subprocess.run(["git", "diff", "--quiet", "--no-ext-diff", revision, "--", *source_scope],
                                 cwd=root, capture_output=True)
        untracked = subprocess.check_output(["git", "ls-files", "--others", "--exclude-standard", "-z",
                                             "--", *source_scope], cwd=root)
        if changed.returncode != 0 or untracked:
            raise ValueError(f"{location}: the active block has unreviewed changes outside docs")


def read_block(root, number, active):
    checklist = root / "docs" / f"BLOCK_{number:02}_CHECKLIST.md"
    requirements, gates = {}, {}
    for line_number, line in enumerate(checklist.read_text(encoding="utf-8").splitlines(), start=1):
        if not ROW_START.match(line):
            continue
        location = f"{checklist.name}:{line_number}"
        cells = [cell.strip() for cell in line.split("|")]
        if len(cells) != 6 or cells[-1] or not all(cells[1:-1]):
            raise ValueError(f"{location}: expected an ID, a criterion, a state and evidence or dependency")
        _, identifier, _, state, detail, _ = cells
        entries = requirements if identifier.startswith("S") else gates
        if identifier in entries:
            raise ValueError(f"{location}: duplicate ID {identifier}")
        if state not in STATES:
            raise ValueError(f"{location}: invalid state {state}")
        if state == "VERIFIED" and not has_evidence(detail, checklist, root):
            raise ValueError(f"{location}: {identifier} requires a local or HTTPS evidence link")
        if identifier == "G11" and state == "VERIFIED":
            check_independent_audit(root, number, active, detail, location)
        entries[identifier] = state

    expected = requirement_ids(number)
    if tuple(requirements) != expected:
        missing = sorted(set(expected) - requirements.keys())
        unexpected = sorted(requirements.keys() - set(expected))
        raise ValueError(f"{checklist.name}: requirement IDs must follow the registered order. "
                         f"Missing: {missing}. Unexpected: {unexpected}")
    if (number <= active or gates) and tuple(gates) != GATE_IDS:
        raise ValueError(f"{checklist.name}: closure controls must include G01 to G12 in order")
    return Block(number, requirements, gates)


# ROCLIC
def read_ledgers(root):
    active_doc = root / "docs" / "BLOCK_STATUS.md"
    status = active_doc.read_text(encoding="utf-8")
    declared = ACTIVE.findall(status)
    if len(declared) != 1 or not 1 <= int(declared[0]) <= len(REQUIREMENT_COUNTS):
        raise ValueError("BLOCK_STATUS.md must declare exactly one valid active block")
    active = int(declared[0])
    blocks = [read_block(root, number, active) for number in range(1, len(REQUIREMENT_COUNTS) + 1)]
    for block in blocks[:active - 1]:
        blockers = block.blockers()
        if blockers:
            raise ValueError(f"block {active:02} cannot be active while block {block.number:02} "
                             f"has open entries: {', '.join(blockers)}")
    verdict = INCOMPLETE if blocks[active - 1].blockers() else COMPLETED
    if RESULT.findall(status) != [verdict]:
        raise ValueError(f"BLOCK_STATUS.md must declare {verdict} for active block {active:02}")
    return active, blocks


def print_summary(active, blocks):
    for block in blocks:
        counts = Counter(block.requirements.values())
        total = len(block.requirements)
        verified = counts["VERIFIED"]
        gates_verified = sum(state == "VERIFIED" for state in block.gates.values())
        label = " (active)" if block.number == active else ""
        verdict = INCOMPLETE if block.number > active or block.blockers() else COMPLETED
        print(f"Block {block.number:02}{label}: {verified}/{total} verified ({verified / total:.1%}), "
              f"{counts['BLOCKED']} blocked, {gates_verified}/{len(GATE_IDS)} closure controls. {verdict}")


def close_block(number, active, blocks):
    if number > active:
        print(f"Block {number:02}: {INCOMPLETE}. Active block is {active:02}.")
        return 1
    blockers = blocks[number - 1].blockers()
    if blockers:
        print(f"Block {number:02}: {INCOMPLETE}. Open entries: {', '.join(blockers)}")
        return 1
    print(f"Block {number:02}: {COMPLETED}")
    return 0


def main(argv=None, root=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--close", type=int, choices=range(1, len(REQUIREMENT_COUNTS) + 1), metavar="BLOCK")
    args = parser.parse_args(argv)
    root = Path(root or Path(__file__).resolve().parent.parent).resolve()
    try:
        active, blocks = read_ledgers(root)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"Invalid block ledger: {error}", file=sys.stderr)
        return 2
    if args.close is not None:
        return close_block(args.close, active, blocks)
    print_summary(active, blocks)
    return 0


if __name__ == "__main__":
    sys.exit(main())
# ROCLIC
