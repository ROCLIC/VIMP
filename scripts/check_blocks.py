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
    (5, 5, 5, 9, 4),
)
GATE_IDS = tuple(f"G{number:02}" for number in range(1, 13))
ROW_START = re.compile(r"^\|\s*(?:S\d|G\d)")
LINK = re.compile(r"\[[^\]\n]+\]\(([^ )]+)\)")
HEADING = re.compile(r"^#{1,6}\s+(.+)$", re.MULTILINE)
REVIEW = re.compile(r"^\*\*Auditoría independiente bloque (\d{2})\*\* `APPROVED` `([a-f0-9]{40})`$",
                    re.MULTILINE)
ARCHIVE = re.compile(r"^\*\*Cierre archivado del bloque (\d{2})\*\* `([a-f0-9]{40})`$", re.MULTILINE)
SECTION = re.compile(r"^#{1,2} (.+)$", re.MULTILINE)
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
    audit_revision: str | None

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


def report_approvals(text, number):
    headings = list(SECTION.finditer(text))
    matches = []
    for index, heading in enumerate(headings):
        if heading.group(0) != f"## Auditoría independiente del bloque {number:02}":
            continue
        end = headings[index + 1].start() if index + 1 < len(headings) else len(text)
        matches.append(REVIEW.findall(text[heading.end():end]))
    if len(matches) != 1:
        return []
    return [revision for block, revision in matches[0] if int(block) == number]


def check_independent_audit(root, number, active, detail, location):
    report = root / "docs" / "VERIFICATION_REPORT.md"
    approvals = report_approvals(report.read_text(encoding="utf-8"), number)
    links = (urlsplit(target) for target in LINK.findall(detail))
    anchor = f"auditoría-independiente-del-bloque-{number:02}"
    links_to_report = any(not link.scheme and not link.netloc and unquote(link.fragment) == anchor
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
    return revision


def ledger_rows(document):
    for line_number, line in enumerate(document.splitlines(), start=1):
        if ROW_START.match(line):
            yield line_number, [cell.strip() for cell in line.split("|")]


def read_block(root, number, active):
    checklist = root / "docs" / f"BLOCK_{number:02}_CHECKLIST.md"
    requirements, gates = {}, {}
    audit_revision = None
    for line_number, cells in ledger_rows(checklist.read_text(encoding="utf-8")):
        location = f"{checklist.name}:{line_number}"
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
            audit_revision = check_independent_audit(root, number, active, detail, location)
        entries[identifier] = state

    expected = requirement_ids(number)
    if tuple(requirements) != expected:
        missing = sorted(set(expected) - requirements.keys())
        unexpected = sorted(requirements.keys() - set(expected))
        raise ValueError(f"{checklist.name}: requirement IDs must follow the registered order. "
                         f"Missing: {missing}. Unexpected: {unexpected}")
    if (number <= active or gates) and tuple(gates) != GATE_IDS:
        raise ValueError(f"{checklist.name}: closure controls must include G01 to G12 in order")
    return Block(number, requirements, gates, audit_revision)


def check_archived_closure(root, block, revision):
    def archived_file(name):
        return subprocess.check_output(["git", "show", f"{revision}:docs/{name}"], cwd=root).decode("utf-8")

    label = f"block {block.number:02}"
    for older, newer in ((revision, "HEAD"), (block.audit_revision, revision)):
        history = subprocess.run(["git", "merge-base", "--is-ancestor", older, newer],
                                 cwd=root, capture_output=True)
        if history.returncode != 0:
            raise ValueError(f"{label}: the archived closure must follow the audit in Git history")
    status = archived_file("BLOCK_STATUS.md")
    if [int(value) for value in ACTIVE.findall(status)] != [block.number] or RESULT.findall(status) != [COMPLETED]:
        raise ValueError(f"{label}: the archived commit must record completion while that block was active")

    checklist = archived_file(f"BLOCK_{block.number:02}_CHECKLIST.md")
    rows = [cells for _, cells in ledger_rows(checklist)]
    expected = requirement_ids(block.number) + GATE_IDS
    if (any(len(cells) != 6 or cells[3] != "VERIFIED" for cells in rows)
            or tuple(cells[1] for cells in rows) != expected):
        raise ValueError(f"{label}: the archived checklist must show all requirements and controls verified")
    audit_row = next(cells for cells in rows if cells[1] == "G11")
    if (REVISION.findall(audit_row[4]) != [block.audit_revision]
            or report_approvals(archived_file("VERIFICATION_REPORT.md"), block.number) != [block.audit_revision]):
        raise ValueError(f"{label}: the archived checklist and report must attest to the approved revision")
    changed = subprocess.run(["git", "diff", "--quiet", "--no-ext-diff", block.audit_revision, revision,
                              "--", ".", ":(exclude)docs/**"], cwd=root, capture_output=True)
    if changed.returncode != 0:
        raise ValueError(f"{label}: the archived closure has unreviewed changes outside docs")


# ROCLIC
def read_ledgers(root):
    active_doc = root / "docs" / "BLOCK_STATUS.md"
    status = active_doc.read_text(encoding="utf-8")
    declared = ACTIVE.findall(status)
    if len(declared) != 1 or not 1 <= int(declared[0]) <= len(REQUIREMENT_COUNTS):
        raise ValueError("BLOCK_STATUS.md must declare exactly one valid active block")
    active = int(declared[0])
    blocks = [read_block(root, number, active) for number in range(1, len(REQUIREMENT_COUNTS) + 1)]
    previous = blocks[:active - 1]
    for block in previous:
        blockers = block.blockers()
        if blockers:
            raise ValueError(f"block {active:02} cannot be active while block {block.number:02} "
                             f"has open entries: {', '.join(blockers)}")
    archives = ARCHIVE.findall(status)
    if sorted(number for number, _ in archives) != [f"{block.number:02}" for block in previous]:
        raise ValueError("BLOCK_STATUS.md must identify one archived closure commit for every previous block")
    archive_commits = dict(archives)
    for block in previous:
        check_archived_closure(root, block, archive_commits[f"{block.number:02}"])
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
