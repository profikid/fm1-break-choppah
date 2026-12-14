#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Regression tests for firmware section classification in tools/size_report.py."""
import importlib.util
import pathlib
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("size_report", ROOT / "tools" / "size_report.py")
SIZE_REPORT = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(SIZE_REPORT)


class SizeReportTests(unittest.TestCase):
    def test_ram_sections_are_not_counted_as_flash(self):
        for section in (".data", ".bss", ".pool", ".app_ram", ".ram_text",
                        ".noinit", ".stack", ".heap", ".sdata", ".tbss"):
            with self.subTest(section=section):
                self.assertTrue(SIZE_REPORT.ram(section))
        for section in (".text", ".rodata", ".bank", ".const"):
            with self.subTest(section=section):
                self.assertFalse(SIZE_REPORT.ram(section))

    def test_objdump_section_parser_keeps_vma_and_lma(self):
        sample = """Sections:
Idx Name          Size      VMA       LMA       File off  Algn
  0 .text         00000010  00001000  00001000  00000100  2**2
                  CONTENTS, ALLOC, LOAD, READONLY, CODE
  1 .app_ram      00000020  20000000  00001010  00000110  2**2
                  CONTENTS, ALLOC, LOAD, CODE
"""
        with tempfile.NamedTemporaryFile("w+", encoding="utf-8") as f:
            f.write(sample)
            f.flush()
            parsed, _ = SIZE_REPORT.sections(f.name)
        self.assertEqual(parsed[0], (".text", 0x10, 0x1000))
        self.assertEqual(parsed[1], (".app_ram", 0x20, 0x20000000))


if __name__ == "__main__":
    unittest.main()
