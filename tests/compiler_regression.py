"""Build the compiler and exercise its file-based interface in temporary directories."""

import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import tempfile
import unittest


SOURCE_DIR = Path(__file__).resolve().parents[1] / "Compiler"
RESOURCES = SOURCE_DIR / "res"
PROGRAM = "program demo(input);\nvar a: integer;\nbegin\n{}\nend.\n"
HISTORICAL = (RESOURCES / "source.txt").read_text()


class CompilerRegression(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        build = tempfile.TemporaryDirectory()
        cls.addClassCleanup(build.cleanup)
        cls.binary = Path(build.name) / "compiler"
        subprocess.run(
            [
                os.environ.get("CXX", "c++"),
                "-std=c++11",
                *shlex.split(os.environ.get("CXXFLAGS", "")),
                *sorted(SOURCE_DIR.glob("*.cc")),
                "-o",
                cls.binary,
            ],
            check=True,
        )

    def compile(self, source):
        with tempfile.TemporaryDirectory() as directory:
            directory = Path(directory)
            shutil.copytree(RESOURCES, directory / "res")
            (directory / "res" / "source.txt").write_text(source)
            output = directory / "output"
            output.mkdir()
            result = subprocess.run(
                [self.binary], cwd=directory, capture_output=True, text=True, timeout=5
            )
            error_file = output / "error.txt"
            self.assertTrue(error_file.exists(), result.stderr)
            errors = error_file.read_text()
            intercode = output / "intercode.txt"
            instructions = (
                [line.split("\t\t", 1)[1] for line in intercode.read_text().splitlines()]
                if intercode.exists()
                else None
            )
            return result, errors, instructions

    def accepted(self, source):
        result, errors, instructions = self.compile(source)
        self.assertEqual(result.returncode, 0, errors + result.stderr)
        self.assertEqual(errors, "")
        self.assertIsNotNone(instructions)
        for instruction in instructions:
            if "goto " in instruction:
                target = instruction.rsplit("goto ", 1)[1]
                self.assertTrue(target.isdigit(), instruction)
                self.assertLessEqual(int(target), len(instructions), instruction)
        return instructions

    def test_and_keeps_its_zero_token_number(self):
        instructions = self.accepted(
            PROGRAM.format("if true and false then a := 1 else a := 2")
        )
        second_operand = int(instructions[0].split()[-1])
        false_branch = int(instructions[second_operand].split()[-1])
        self.assertEqual(instructions[false_branch], "a := 2")

    def test_if_without_else_skips_its_body_on_false(self):
        instructions = self.accepted(PROGRAM.format("if false then a := 1;"))
        false_branch = int(instructions[0].split()[-1])
        self.assertEqual(false_branch, len(instructions))
        self.assertEqual(instructions[1], "a := 1")

    def test_original_sample_reports_undefined_names(self):
        result, errors, instructions = self.compile(HISTORICAL)
        self.assertEqual(result.returncode, 1, result.stderr)
        for name in ("m", "n", "d", "mm"):
            self.assertRegex(errors, rf"(?m)^Line \d+, Undeclared identifier: {name}$")
        self.assertIsNone(instructions)

    def test_corrected_sample_returns_from_subprogram_after_repeat(self):
        corrected = HISTORICAL.replace("c : real;", "c,m,n,mm,d : real;")
        instructions = self.accepted(corrected)
        repeat_exit = next(
            re.fullmatch(r"if mm > 20 then goto (\d+)", line)
            for line in instructions
            if line.startswith("if mm > 20 then goto ")
        )
        self.assertEqual(instructions[int(repeat_exit[1])], "RET")

    def test_undeclared_assignment_target_has_a_source_line(self):
        result, errors, instructions = self.compile(PROGRAM.format("// example\nmissing := a"))
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertIn("Line 5, Undeclared identifier: missing", errors)
        self.assertIsNone(instructions)

    def test_empty_source_reports_a_syntax_error(self):
        result, errors, instructions = self.compile("")
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertIn("Line 1, Unexpected token:", errors)
        self.assertIsNone(instructions)


if __name__ == "__main__":
    unittest.main()
