# ROCLIC
"""Regression checks for the block completion gate."""

from contextlib import redirect_stderr, redirect_stdout
from io import StringIO
from pathlib import Path
import subprocess
import tempfile
import unittest

from scripts import check_blocks as gate


AUDIT_LINK = "VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-01"


class BlockGateTest(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name).resolve()
        self.git("init", "-q")
        self.source = self.root / "source.txt"
        self.source.write_text("Reviewed baseline\n", encoding="utf-8")
        self.git("add", "source.txt")
        self.commit("Reviewed baseline")
        self.revision = self.git("rev-parse", "HEAD").strip()
        self.docs = self.root / "docs"
        self.docs.mkdir()
        self.report = self.docs / "VERIFICATION_REPORT.md"
        self.report.write_text(
            f"## Auditoría independiente del bloque 01\n\n"
            f"**Auditoría independiente bloque 01** `APPROVED` `{self.revision}`\n\n## Other section\n",
            encoding="utf-8",
        )
        self.status(1, gate.INCOMPLETE)
        self.write_block(1, "PENDING", "PENDING")
        for number in range(2, len(gate.REQUIREMENT_COUNTS) + 1):
            self.write_block(number, "PENDING")

    def git(self, *args):
        return subprocess.check_output(["git", *args], cwd=self.root, text=True)

    def commit(self, message):
        self.git("-c", "user.name=VIMP test", "-c", "user.email=test@example.invalid",
                 "-c", "commit.gpgsign=false", "commit", "-qm", message)

    def status(self, active, result, archive=None):
        historic = f"**Cierre archivado del bloque 01** `{archive}`\n" if archive else ""
        (self.docs / "BLOCK_STATUS.md").write_text(
            f"**Bloque activo** {active}\n**Resultado del bloque activo** `{result}`\n{historic}", encoding="utf-8"
        )

    def write_block(self, number, requirement_state, gate_state=None):
        path = self.docs / f"BLOCK_{number:02}_CHECKLIST.md"
        rows = [f"| {key} | Criterion | {requirement_state} | [Proof](VERIFICATION_REPORT.md) |"
                for key in gate.requirement_ids(number)]
        if gate_state is not None:
            rows.extend(f"| {key} | Control | {gate_state} | `{self.revision}` "
                        f"[Proof]({AUDIT_LINK if key == 'G11' else 'VERIFICATION_REPORT.md'}) |"
                        for key in gate.GATE_IDS)
        path.write_text("\n".join(rows) + "\n", encoding="utf-8")
        return path

    def run_gate(self, *args):
        output = StringIO()
        with redirect_stdout(output), redirect_stderr(output):
            result = gate.main(args, root=self.root)
        return result, output.getvalue()

    # ROCLIC
    def test_incomplete_active_block_is_valid_but_cannot_close(self):
        self.assertEqual(self.run_gate()[0], 0)
        code, output = self.run_gate("--close", "1")
        self.assertEqual(code, 1)
        self.assertIn(gate.INCOMPLETE, output)
        self.assertIn("S01-01", output)

    def test_only_full_requirements_and_closure_controls_can_close(self):
        for incomplete in gate.STATES - {"VERIFIED"}:
            with self.subTest(state=incomplete):
                self.write_block(1, "VERIFIED", incomplete)
                self.assertEqual(self.run_gate("--close", "1")[0], 1)
                self.write_block(1, incomplete, "VERIFIED")
                self.assertEqual(self.run_gate("--close", "1")[0], 1)
        self.write_block(1, "VERIFIED", "VERIFIED")
        self.status(1, gate.COMPLETED)
        self.assertEqual(self.run_gate("--close", "1")[0], 0)
        self.assertEqual(self.run_gate("--close", "2")[0], 1)

    def test_rejects_advancing_with_an_incomplete_predecessor(self):
        self.status(2, gate.INCOMPLETE)
        self.write_block(2, "PENDING", "PENDING")
        code, output = self.run_gate()
        self.assertEqual(code, 2)
        self.assertIn("cannot be active", output)

    def test_rejects_false_completed_verdict(self):
        self.status(1, gate.COMPLETED)
        code, output = self.run_gate()
        self.assertEqual(code, 2)
        self.assertIn("must declare BLOCK INCOMPLETE", output)

    def test_rejects_removed_requirements_and_duplicate_ids(self):
        path = self.write_block(1, "PENDING", "PENDING")
        first, rest = path.read_text(encoding="utf-8").split("\n", 1)
        path.write_text(rest, encoding="utf-8")
        self.assertIn("Missing: ['S01-01']", self.run_gate()[1])
        path.write_text(f"{first}\n{first}\n{rest}", encoding="utf-8")
        self.assertIn("duplicate ID S01-01", self.run_gate()[1])

    def test_verified_rows_require_evidence_file_or_https_link(self):
        path = self.write_block(1, "VERIFIED", "PENDING")
        text = path.read_text(encoding="utf-8")
        for target in ("missing.md", "../../outside.md", "file:///local/report.md", "#self",
                       "VERIFICATION_REPORT.md#missing-section"):
            with self.subTest(target=target):
                path.write_text(text.replace("VERIFICATION_REPORT.md", target), encoding="utf-8")
                self.assertIn("requires a local or HTTPS evidence link", self.run_gate()[1])

    def test_independent_audit_must_attest_to_the_same_revision(self):
        self.write_block(1, "VERIFIED", "VERIFIED")
        self.status(1, gate.COMPLETED)
        approved = self.report.read_text(encoding="utf-8")
        marker = f"**Auditoría independiente bloque 01** `APPROVED` `{self.revision}`"
        without_approval = approved.replace(marker, "")
        for invalid in (without_approval, without_approval + marker + "\n",
                        approved.replace(self.revision, "b" * 40)):
            self.report.write_text(invalid, encoding="utf-8")
            self.assertIn("independent audit requires an approved report", self.run_gate()[1])
        self.report.write_text(approved, encoding="utf-8")
        self.assertEqual(self.run_gate("--close", "1")[0], 0)

    def test_rejects_approved_hash_outside_history_or_unreviewed_source(self):
        path = self.write_block(1, "VERIFIED", "VERIFIED")
        self.status(1, gate.COMPLETED)
        approved = self.report.read_text(encoding="utf-8")
        entries = path.read_text(encoding="utf-8")
        unknown = "b" * 40
        path.write_text(entries.replace(self.revision, unknown), encoding="utf-8")
        self.report.write_text(approved.replace(self.revision, unknown), encoding="utf-8")
        self.assertIn("must be in the Git history", self.run_gate()[1])

        self.report.write_text(approved, encoding="utf-8")
        path.write_text(entries, encoding="utf-8")
        self.source.write_text("Unreviewed change\n", encoding="utf-8")
        self.assertIn("unreviewed changes outside docs", self.run_gate()[1])

        self.source.write_text("Reviewed baseline\n", encoding="utf-8")
        (self.root / "new-source.txt").write_text("Unreviewed source\n", encoding="utf-8")
        self.assertIn("unreviewed changes outside docs", self.run_gate()[1])

    def test_archived_audit_allows_source_work_in_the_next_block(self):
        self.write_block(1, "VERIFIED", "VERIFIED")
        self.status(1, gate.COMPLETED)
        self.git("add", "docs")
        self.commit("Archive the closed block")
        closure = self.git("rev-parse", "HEAD").strip()
        self.write_block(2, "PENDING", "PENDING")
        self.status(2, gate.INCOMPLETE, archive=closure)
        self.source.write_text("Work on the active block\n", encoding="utf-8")
        self.assertEqual(self.run_gate()[0], 0)

    def test_rejects_premature_transition_and_mixed_archive(self):
        self.write_block(1, "VERIFIED", "VERIFIED")
        self.write_block(2, "PENDING", "PENDING")
        self.status(2, gate.INCOMPLETE)
        self.assertIn("must identify one archived closure commit", self.run_gate()[1])

        self.status(1, gate.COMPLETED)
        self.source.write_text("Unreviewed change in the closure commit\n", encoding="utf-8")
        self.git("add", "docs", "source.txt")
        self.commit("Mix unreviewed code with the closure")
        closure = self.git("rev-parse", "HEAD").strip()
        self.status(2, gate.INCOMPLETE, archive=closure)
        self.assertIn("archived closure has unreviewed changes outside docs", self.run_gate()[1])

    def test_requires_independent_report_link(self):
        path = self.write_block(1, "VERIFIED", "VERIFIED")
        self.status(1, gate.COMPLETED)
        lines = path.read_text(encoding="utf-8").splitlines(keepends=True)
        path.write_text(
            "".join(line.replace(AUDIT_LINK, "VERIFICATION_REPORT.md#other-section")
                    if line.startswith("| G11 ") else line for line in lines), encoding="utf-8"
        )
        self.assertIn("independent audit requires an approved report", self.run_gate()[1])


if __name__ == "__main__":
    unittest.main()
# ROCLIC
