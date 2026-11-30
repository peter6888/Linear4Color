"""Integration checks for audit scope, semantic resume and failure reporting."""
import contextlib
import fcntl
import importlib.util
import io
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("audit_closure", ROOT / "scripts/audit_closure.py")
audit = importlib.util.module_from_spec(spec)
spec.loader.exec_module(audit)
EXECUTABLE, EXAMPLES = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()


class AuditTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.configs, self.output = self.root / "configs", self.root / "out"
        self.configs.mkdir()
        shutil.copyfile(EXAMPLES / "D0000.conf", self.configs / "a.conf")

    def run_audit(self, *extra, expected=0):
        args = [str(self.configs), "--output", str(self.output), "--executable", str(EXECUTABLE), *extra]
        with contextlib.redirect_stdout(io.StringIO()):
            result = audit.main(args)
        report = json.loads((self.output / "manifest.json").read_text())
        self.assertEqual(result, expected, json.dumps(report, indent=2, sort_keys=True))
        return report

    def test_resume_revalidates_and_repairs_tampering(self):
        first = self.run_audit()
        self.assertEqual(first["counts"], {"complete": 1})
        row = first["rows"][0]
        self.assertGreater(row["generation_seconds"], 0)
        self.assertGreater(row["verification_seconds"], 0)
        self.assertGreaterEqual(row["seconds"] + .00001, row["generation_seconds"] + row["verification_seconds"])
        self.assertEqual(first["phase_totals"]["generation_seconds"], row["generation_seconds"])
        self.assertGreaterEqual(first["elapsed_seconds"], row["seconds"])
        proof = self.output / "a.conf.closure"
        original = proof.read_text()
        resumed = self.run_audit("--resume")
        self.assertTrue(resumed["rows"][0]["reused"])
        self.assertEqual(resumed["rows"][0]["generation_seconds"], 0)
        self.assertGreater(resumed["rows"][0]["verification_seconds"], 0)
        self.assertEqual(resumed["rows"][0]["proof_sha256"], audit.sha256(proof))
        proof.write_text("L4C_CLOSURE_V1 broken\n")
        invalid = self.run_audit("--verify-only", expected=2)
        self.assertEqual(invalid["counts"], {"invalid_certificate": 1})
        repaired = self.run_audit("--resume")
        self.assertEqual(repaired["rows"][0]["cache_status"], "invalid_certificate")
        self.assertEqual(proof.read_text(), original)
        # A fabricated manifest 'complete' flag cannot make a bad proof reusable.
        proof.write_text("invalid\n")
        forged = json.loads((self.output / "manifest.json").read_text())
        forged["counts"] = {"complete": 9999}
        (self.output / "manifest.json").write_text(json.dumps(forged))
        self.assertEqual(self.run_audit("--resume")["counts"], {"complete": 1})

    def test_reported_and_legacy_limits(self):
        self.assertEqual(audit.detect_limits(EXECUTABLE, 5)["ring_max"], 11)
        legacy = self.root / "legacy-tool"
        legacy.write_text("#!" + sys.executable + "\nimport sys\nsys.exit(1)\n")
        legacy.chmod(0o755)
        self.assertEqual(audit.detect_limits(legacy, 5),
                         {"ring_min": 3, "ring_max": 10, "vertices_max": 64, "source": "legacy_fallback"})
        malformed = self.root / "malformed-limits-tool"
        malformed.write_text("#!" + sys.executable + "\nprint('ring_min=3 ring_max=99 vertices_max=64')\n")
        malformed.chmod(0o755)
        self.assertEqual(audit.detect_limits(malformed, 5)["source"], "legacy_fallback")
        shutil.copyfile(EXAMPLES / "D0017.conf", self.configs / "large.conf")
        # Debug + ASan/UBSan can exceed the operational 30-second default.
        # This is a capability/correctness check, not a latency benchmark.
        report = self.run_audit("--timeout", "120")
        self.assertEqual(report["counts"], {"complete": 2})
        self.assertEqual(report["engine_limits"]["ring_max"], 11)
        self.assertEqual(report["engine_limits"]["source"], "reported")

    def test_ring_filter_and_explicit_trial(self):
        shutil.copyfile(EXAMPLES / "D0026.conf", self.configs / "large.conf")
        (self.configs / "broken.conf").write_text("invalid header\n")
        default = self.run_audit("--ring-size", "12", "--limit", "1", expected=2)
        self.assertEqual(default["counts"], {"unsupported": 1})
        self.assertEqual(default["scope"], "ring_filter")
        self.assertEqual((default["discovered"], default["matched"], default["selected"]), (3, 1, 1))
        self.assertEqual(default["filter_invalid_headers"], ["broken.conf"])
        trial = self.run_audit("--experimental-ring12", "--ring-size", "12", "--limit", "1", "--move-budget", "0", expected=2)
        self.assertEqual(trial["counts"], {"unknown": 1})
        self.assertEqual(trial["engine_limits"]["ring_max"], 12)
        self.assertEqual(trial["rows"][0]["moves"], 0)
        checked = self.run_audit("--experimental-ring12", "--ring-size", "12", "--verify-only", expected=2)
        self.assertEqual(checked["counts"], {"partial": 1})
        self.assertEqual(checked["phase_totals"]["generation_seconds"], 0)
        self.assertEqual(checked["engine_flags"], ["--experimental-ring12"])

    def test_trial_guards_and_budget_arguments(self):
        conf = str(EXAMPLES / "D0026.conf")
        commands = [[str(EXECUTABLE), conf],
                    [str(EXECUTABLE), "--move-budget", "-1", str(EXAMPLES / "D0000.conf")],
                    [str(EXECUTABLE), "--move-budget", "18446744073709551616", str(EXAMPLES / "D0000.conf")],
                    [str(EXECUTABLE.parent / "l4c_abstract"), conf],
                    [str(EXECUTABLE.parent / "l4c_extend"), "--census", conf]]
        for command in commands:
            result = subprocess.run(command, capture_output=True, text=True, timeout=5)
            self.assertEqual(result.returncode, 1)
            self.assertTrue(result.stderr)
        legacy = self.root / "only-ring11"
        legacy.write_text("#!" + sys.executable + "\nprint('ring_min=3 ring_max=11 vertices_max=64')\n")
        legacy.chmod(0o755)
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            audit.main([str(self.configs), "--output", str(self.output), "--executable", str(legacy), "--experimental-ring12"])
        self.assertFalse((self.output / "manifest.json").exists())

    def test_offset_windows_and_resume(self):
        for name in ("b.conf", "c.conf"):
            shutil.copyfile(EXAMPLES / "D0000.conf", self.configs / name)
        shutil.copyfile(EXAMPLES / "D0026.conf", self.configs / "aa.conf")
        flags = ("--ring-size", "6", "--offset", "1", "--limit", "1")
        report = self.run_audit(*flags)
        self.assertEqual((report["matched"], report["selected"]), (3, 1))
        self.assertEqual(report["scope"], "ring_filter_window")
        self.assertEqual(report["selection_offset"], 1)
        self.assertEqual(report["rows"][0]["file"], "b.conf")
        checked = self.run_audit(*flags, "--verify-only")
        self.assertEqual(checked["phase_totals"]["generation_seconds"], 0)
        resumed = self.run_audit(*flags, "--resume")
        self.assertEqual(resumed["counts"], {"complete": 1})
        plain = self.run_audit("--offset", "2", "--limit", "1")
        self.assertEqual(plain["scope"], "filename_window")
        self.assertEqual(plain["rows"][0]["file"], "b.conf")
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            self.run_audit("--offset", "-1")

    def test_scope_and_distinct_noncoverage(self):
        shutil.copyfile(EXAMPLES / "D0000.conf", self.configs / "b.conf")
        (self.configs / "bad.conf").write_text("invalid header\n")
        (self.configs / "z.conf").write_text("19 18\n19 18 " + " ".join(map(str, range(1, 19))) + "\n")
        partial = self.run_audit("--limit", "1")
        self.assertEqual((partial["discovered"], partial["selected"], partial["processed"]), (4, 1, 1))
        self.assertEqual(partial["scope"], "filename_prefix")
        all_files = self.run_audit("--resume", expected=2)
        self.assertEqual(all_files["counts"], {"complete": 2, "invalid_input": 1, "unsupported": 1})
        self.assertEqual(all_files["scope"], "all_discovered")
        self.assertEqual(all_files["rings"], {"6": 2, "18": 1, "invalid": 1})

    def test_verify_only_never_runs_search(self):
        missing = self.run_audit("--verify-only", expected=2)
        self.assertEqual(missing["counts"], {"missing_certificate": 1})
        self.assertFalse((self.output / "a.conf.closure").exists())
        self.run_audit()
        verified = self.run_audit("--verify-only")
        self.assertEqual(verified["counts"], {"complete": 1})
        self.assertEqual(verified["mode"], "verify-only")
        self.assertEqual(verified["phase_totals"]["generation_seconds"], 0)
        self.assertGreater(verified["phase_totals"]["verification_seconds"], 0)
        self.assertNotIn("nodes", verified["rows"][0])
        self.assertIn("nodes", json.loads((self.output / "last_search.json").read_text())["rows"][0])
        self.assertEqual(json.loads((self.output / "last_verification.json").read_text())["mode"], "verify-only")

    def test_partial_certificate_is_not_complete(self):
        self.output.mkdir()
        proof = self.output / "a.conf.closure"
        # Rank -1 rows make no claims; this is a valid zero-coverage certificate.
        proof.write_text("L4C_CLOSURE_V1\n6 10 31\n" + "-1\n" * 31)
        partial = self.run_audit("--verify-only", expected=2)
        self.assertEqual(partial["counts"], {"partial": 1})
        self.assertEqual(partial["rows"][0]["certified"], 0)
        self.assertEqual(self.run_audit("--resume")["counts"], {"complete": 1})

    def test_audit_timeout_statuses(self):
        self.output.mkdir()
        slow = self.root / "slow-tool"
        slow.write_text("#!" + sys.executable + "\nimport time\ntime.sleep(1)\n")
        slow.chmod(0o755)
        row = audit.audit_one(self.configs / "a.conf", self.output, slow, .01)
        self.assertEqual(row["status"], "search_timeout")
        shutil.copyfile(EXAMPLES / "D0000.closure", self.output / "a.conf.closure")
        row = audit.audit_one(self.configs / "a.conf", self.output, slow, .01, verify_only=True)
        self.assertEqual(row["status"], "verification_timeout")

    def test_input_changed_during_generation(self):
        self.output.mkdir()
        wrapper = self.root / "changing-tool"
        wrapper.write_text(
            "#!" + sys.executable + "\nimport os, sys\nfrom pathlib import Path\n"
            "if sys.argv[1] != '--verify':\n"
            "    source = Path(sys.argv[1])\n"
            "    source.write_text(source.read_text() + '\\n')\n"
            + "os.execv(" + repr(str(EXECUTABLE)) + ", [" + repr(str(EXECUTABLE)) + "] + sys.argv[1:])\n")
        wrapper.chmod(0o755)
        row = audit.audit_one(self.configs / "a.conf", self.output, wrapper, 5)
        self.assertEqual(row["status"], "input_changed")

    def test_output_directory_lock(self):
        self.output.mkdir()
        with (self.output / ".audit.lock").open("a+") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                self.run_audit()
        self.assertEqual(self.run_audit()["counts"], {"complete": 1})

    def test_timeout_and_unrelated_output_guard(self):
        slow = self.root / "slow.py"
        slow.write_text("import time\ntime.sleep(1)\n")
        result = audit.invoke([sys.executable, str(slow)], .01)
        self.assertTrue(result["timeout"])
        self.output.mkdir()
        (self.output / "manifest.json").write_text('{"unrelated": true}')
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            self.run_audit()
        self.assertEqual(json.loads((self.output / "manifest.json").read_text()), {"unrelated": True})


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]])
