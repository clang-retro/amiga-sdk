"""Checks tools/completeness.py on the files of this repository."""
import os
import subprocess
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(HERE, "..", "tools", "completeness.py")

# The link library functions that os/README.md says libamiga.a does not have.
NOT_PROVIDED = {"afp", "arnd", "dbf", "fpa", "fpbcd",
                "CheckRexxMsg", "GetRexxVar", "SetRexxVar"}


class Completeness(unittest.TestCase):
    """Runs the tool without an NDK and checks its result."""

    def test_missing_is_documented(self):
        """Make sure that each missing item is in the os/README.md list."""
        sys.path.insert(0, os.path.dirname(TOOL))
        import completeness
        r = completeness.measure(type("A", (), {"ndk": None, "sysroot": None})())
        missing = set()
        for a in r["areas"].values():
            missing.update(a["missing"])
        self.assertEqual(missing, NOT_PROVIDED)
        self.assertGreater(r["areas"]["libraries"]["total"], 1000)

    def test_command_line(self):
        """Make sure that the command runs and that --check works."""
        out = subprocess.run([sys.executable, TOOL, "--check", "99"],
                             capture_output=True, text=True)
        self.assertEqual(out.returncode, 0, out.stderr)
        self.assertIn("total", out.stdout)


if __name__ == "__main__":
    unittest.main()
