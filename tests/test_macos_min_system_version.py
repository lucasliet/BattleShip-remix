#!/usr/bin/env python3
"""Unit tests for scripts/macos/min-system-version.sh, with fake `file` and `otool` commands."""

from __future__ import annotations

import os
import subprocess
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts/macos/min-system-version.sh"
FAKE_FILE = '#!/bin/sh\ngrep -q "cmd LC_" "$2" && echo "Mach-O 64-bit arm64" || echo "ASCII text"\n'
FAKE_OTOOL = '#!/bin/sh\ncat "$2"\n'


def build_version(minos: str) -> str:
    return f"      cmd LC_BUILD_VERSION\n platform 1\n    minos {minos}\n      sdk 99.0\n      cmd LC_SOURCE_VERSION\n  version 98.0\n"


def version_min(version: str) -> str:
    return f"      cmd LC_VERSION_MIN_MACOSX\n  cmdsize 16\n  version {version}\n      sdk 99.0\n"


class TestMinSystemVersion(unittest.TestCase):
    def setUp(self) -> None:
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.commands = Path(tmp.name) / "bin"
        self.app = Path(tmp.name) / "Some App.app"
        self.commands.mkdir()
        self.app.mkdir()
        for name, text in (("file", FAKE_FILE), ("otool", FAKE_OTOOL)):
            command = self.commands / name
            command.write_text(text)
            command.chmod(0o755)

    def run_script(self, files: dict[str, str]) -> subprocess.CompletedProcess[str]:
        for name, text in files.items():
            (self.app / name).write_text(text)
        env = {**os.environ, "PATH": f"{self.commands}:{os.environ['PATH']}"}
        return subprocess.run(["bash", str(SCRIPT), str(self.app)], env=env, capture_output=True, text=True, check=False)

    def test_uses_the_highest_version_of_the_bundle(self) -> None:
        result = self.run_script({"game": build_version("15.0"), "lib a.dylib": build_version("15.4"), "old": version_min("10.13")})
        self.assertEqual((result.returncode, result.stdout), (0, "15.4\n"))

    def test_compares_versions_as_numbers(self) -> None:
        result = self.run_script({"a": build_version("9.0"), "b": version_min("10.9"), "c": version_min("10.13")})
        self.assertEqual(result.stdout, "10.13\n")

    def test_ignores_files_that_are_not_mach_o(self) -> None:
        result = self.run_script({"game": build_version("15.0"), "notes.txt": "minos 99.0\n"})
        self.assertEqual(result.stdout, "15.0\n")

    def test_fails_without_a_mach_o_file(self) -> None:
        result = self.run_script({"notes.txt": "text\n"})
        self.assertEqual(result.returncode, 1)
        self.assertIn("no Mach-O file", result.stderr)


if __name__ == "__main__":
    unittest.main()
