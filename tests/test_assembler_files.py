"""Exercise the two CLI processes with disposable source and binary files."""

import os
from pathlib import Path
import re
import resource
import signal
import subprocess
import tempfile
import unittest

PROGRAM = b"LDI A, 42\nSTA 0xEF\nHALT\n"


def limit_output():
    signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
    resource.setrlimit(resource.RLIMIT_FSIZE, (1, 1))


class AssemblerFiles(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.source = Path(folder.name, "source.asm")
        self.output = Path(folder.name, "image.bin")
        self.source.write_bytes(PROGRAM)
        self.output.write_bytes(b"old")

    def assemble(self, destination=None, **options):
        return subprocess.run(
            ["build/vm8asm", self.source, destination or self.output],
            capture_output=True,
            **options,
        )

    def test_cannot_replace_source(self):
        link = self.source.with_name("link")
        alias = self.source.with_name("alias")
        link.symlink_to(self.source)
        os.link(self.source, alias)
        for output in (self.source, link, alias):
            with self.subTest(output=output):
                self.assertNotEqual(self.assemble(output).returncode, 0)
                self.assertEqual(self.source.read_bytes(), PROGRAM)
                self.assertTrue(os.path.samefile(output, self.source))

    def test_incomplete_write_preserves_previous_output(self):
        result = self.assemble(preexec_fn=limit_output)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn(b"could not save", result.stderr)
        self.assertEqual(self.output.read_bytes(), b"old")
        self.assertEqual(set(self.source.parent.iterdir()), {self.output, self.source})

    def test_invalid_sources_leave_output_untouched(self):
        for source in (
            b"",
            b"; empty\n",
            b"LDI A, 1\r2\nHALT",
            b"HALT\r",
            b";" + "á".encode() * 128,
        ):
            with self.subTest(source=source):
                self.source.write_bytes(source)
                self.assertNotEqual(self.assemble().returncode, 0)
                self.assertEqual(self.output.read_bytes(), b"old")

    def test_bom_and_utf8_boundary(self):
        for newline in ("\n", "\r\n"):
            self.source.write_text("\ufeff;" + "á" * 127 + newline + ".BYTE 0", encoding="utf-8")
            self.assertEqual(self.assemble().returncode, 0)
            self.assertEqual(self.output.read_bytes(), b"\0")

    def test_every_instruction_example_matches_the_help(self):
        help_text = subprocess.check_output(["build/vm8", "help"], text=True)
        cards = [block for block in help_text.split("\n\n") if "Opcode:" in block]
        self.assertEqual(len(cards), 23)
        for card in cards:
            example = re.search(r"Assembly example: (.+)", card)[1]
            encoding = re.search(r"Encoding(?: example)?: (.+)", card)[1]
            with self.subTest(example=example):
                self.assertIn("Cycles: 1", card)
                self.assertIn("Example result:", card)
                self.source.write_text(example + "\n")
                self.assertEqual(self.assemble().returncode, 0)
                self.assertEqual(
                    self.output.read_bytes(), bytes(int(b, 16) for b in encoding.split())
                )

    def test_invalid_input_prefix(self):
        self.assertEqual(self.assemble().returncode, 0)
        self.assertEqual(self.output.read_bytes(), bytes.fromhex("10 2A 41 EF 01"))
        for value in ("0x0x1", "0X0X0F"):
            result = subprocess.run(
                ["build/vm8", "run", self.output, "--input", value], capture_output=True
            )
            self.assertNotEqual(result.returncode, 0)


if __name__ == "__main__":
    unittest.main()
