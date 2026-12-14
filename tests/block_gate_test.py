# ROCLIC
"""Regression checks for the block completion gate."""

from contextlib import redirect_stderr, redirect_stdout
from io import StringIO
from pathlib import Path
import tempfile
import unittest

from scripts import check_blocks as gate


REVIEW_SHA = "a" * 40


class BlockGateTest(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name).resolve()
        self.docs = self.root / "docs"
        self.docs.mkdir()
        self.report = self.docs / "VERIFICATION_REPORT.md"
        self.report.write_text(
            f"# Example proof\n\n**Auditoría independiente bloque 01** `APPROVED` `{REVIEW_SHA}`\n",
            encoding="utf-8",
        )
        self.status(1, gate.INCOMPLETE)
        self.write_block(1, "PENDING", "PENDING")
        for number in range(2, len(gate.REQUIREMENT_COUNTS) + 1):
            self.write_block(number, "PENDING")

    def status(self, active, result):
        (self.docs / "BLOCK_STATUS.md").write_text(
            f"**Bloque activo** {active}\n**Resultado del bloque activo** `{result}`\n", encoding="utf-8"
        )

    def write_block(self, number, requirement_state, gate_state=None):
        path = self.docs / f"BLOCK_{number:02}_CHECKLIST.md"
        rows = [f"| {key} | Criterion | {requirement_state} | [Proof](VERIFICATION_REPORT.md) |"
                for key in gate.requirement_ids(number)]
        if gate_state is not None:
            rows.extend(f"| {key} | Control | {gate_state} | `{REVIEW_SHA}` [Proof](VERIFICATION_REPORT.md) |"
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
        for invalid in ("# Proof only", approved.replace(REVIEW_SHA, "b" * 40)):
            self.report.write_text(invalid, encoding="utf-8")
            self.assertIn("independent audit requires an approved report", self.run_gate()[1])
        self.report.write_text(approved, encoding="utf-8")
        self.assertEqual(self.run_gate("--close", "1")[0], 0)


if __name__ == "__main__":
    unittest.main()
# ROCLIC
