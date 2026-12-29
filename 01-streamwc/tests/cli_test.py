#!/usr/bin/env python3
"""Integration and differential tests for the StreamWC executable."""

import itertools
import os
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile
import unittest

BINARY: Path
ENV = dict(os.environ, LC_ALL="C", POSIXLY_CORRECT="1")
TIMEOUT = 15
RANDOM_SEED = 0xC0FFEE
RANDOM_CASES = 128

SAMPLES = (
    (b"", (0, 0, 0)),
    (b"abc", (0, 1, 3)),
    (b"a b\ncd", (1, 3, 6)),
    (b"a\r\nb\t\t", (1, 2, 6)),
    (b"a\x00b \xff\n", (1, 2, 6)),
    (b"a\vb\fc", (0, 3, 5)),
    (b"a\xa0z", (0, 1, 3)),
    (b" \t\n\v\f\r", (1, 0, 6)),
    (b"\n\n\n", (3, 0, 3)),
    (b"\t  hello  \r\nworld\t", (1, 2, 18)),
    (b"a\nlast", (1, 2, 6)),
    (b"a\rb\r", (0, 2, 4)),
    (b"\x00", (0, 1, 1)),
    (b"\x80\xff\x00\xa0", (0, 1, 4)),
)


def output(counts):
    return (" ".join(str(value) for value in counts) + "\n").encode("ascii")


def run_cli(*args, data=b"", cwd=None):
    return subprocess.run(
        [str(BINARY), *args],
        input=data,
        capture_output=True,
        cwd=cwd,
        env=ENV,
        timeout=TIMEOUT,
        check=False,
    )


class CliTest(unittest.TestCase):
    def assert_success(self, result, expected):
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, output(expected))

    def assert_failure(self, result, code):
        self.assertEqual(result.returncode, code, result.stderr)
        self.assertEqual(result.stdout, b"")
        self.assertTrue(result.stderr.strip(), "Expected an error message on stderr")

    def test_examples_from_stdin(self):
        for data, expected in SAMPLES:
            with self.subTest(data=data):
                self.assert_success(run_cli(data=data), expected)
                self.assert_success(run_cli("-", data=data), expected)

    def test_examples_from_files(self):
        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "sample with spaces.bin"
            for data, expected in SAMPLES:
                with self.subTest(data=data):
                    file.write_bytes(data)
                    self.assert_success(run_cli(str(file)), expected)

    def test_flag_subsets_and_order(self):
        data = b"a b\ncd"
        counts = {"-l": 1, "-w": 3, "-c": 6}
        flags = tuple(counts)

        for size in range(1, len(flags) + 1):
            for selected in itertools.permutations(flags, size):
                with self.subTest(flags=selected):
                    expected = tuple(counts[flag] for flag in flags if flag in selected)
                    self.assert_success(run_cli(*selected, data=data), expected)
                    self.assert_success(run_cli(*selected, "-", data=data), expected)

    def test_flags_with_file(self):
        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "input.bin"
            file.write_bytes(b"a b\ncd")
            self.assert_success(run_cli("-c", "-l", str(file)), (1, 6))
            self.assert_success(run_cli("-w", str(file)), (3,))

    def test_filename_starting_with_dash(self):
        with tempfile.TemporaryDirectory() as directory:
            (Path(directory) / "-input").write_bytes(b"a b\ncd")
            self.assert_success(run_cli("./-input", cwd=directory), (1, 3, 6))

    def test_usage_errors(self):
        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "input.bin"
            file.write_bytes(b"abc\n")

            cases = (
                ("",),
                ("-x",),
                ("--unknown",),
                ("-lw",),
                ("-cl",),
                ("-l", "-l"),
                ("-w", "-w"),
                ("-c", "-c"),
                ("-l", "-w", "-l"),
                (str(file), str(file)),
                ("-", "-"),
                (str(file), "-"),
                ("-", str(file)),
                (str(file), "-l"),
                ("-", "-c"),
            )
            for args in cases:
                with self.subTest(args=args):
                    self.assert_failure(run_cli(*args), 2)

    def test_nonexistent_file(self):
        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "missing.bin"
            self.assert_failure(run_cli(str(file)), 1)
            self.assert_failure(run_cli("-l", str(file)), 1)

    def test_read_error_from_directory_as_stdin(self):
        # Linux allows opening a directory, but read() on that FD fails with EISDIR.
        # Passing the already-open FD as stdin exercises the read-error path.
        with tempfile.TemporaryDirectory() as directory:
            fd = os.open(directory, os.O_RDONLY | os.O_DIRECTORY)
            try:
                result = subprocess.run(
                    [str(BINARY)],
                    stdin=fd,
                    capture_output=True,
                    env=ENV,
                    timeout=TIMEOUT,
                    check=False,
                )
            finally:
                os.close(fd)

            self.assert_failure(result, 1)

    def test_very_long_word(self):
        word_size = 4 * 1024 * 1024
        data = b"x" * word_size + b"\nlast"
        expected = (1, 2, word_size + 5)
        self.assert_success(run_cli(data=data), expected)

        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "long.bin"
            file.write_bytes(data)
            self.assert_success(run_cli(str(file)), expected)

    def test_random_differential_against_gnu_wc(self):
        wc = shutil.which("wc")
        self.assertIsNotNone(wc, "GNU coreutils wc is required")

        rng = random.Random(RANDOM_SEED)
        separators = b" \t\n\v\f\r"

        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "random.bin"
            for trial in range(RANDOM_CASES):
                size = rng.randint(0, 8192)
                if trial % 2:
                    # Include many word boundaries as well as arbitrary bytes.
                    data = bytes(
                        rng.choice(separators) if rng.random() < 0.3 else rng.randrange(256)
                        for _ in range(size)
                    )
                else:
                    data = rng.randbytes(size)

                with self.subTest(seed=RANDOM_SEED, trial=trial, size=size):
                    reference = subprocess.run(
                        [wc, "-l", "-w", "-c"],
                        input=data,
                        capture_output=True,
                        env=ENV,
                        timeout=TIMEOUT,
                        check=True,
                    )
                    expected = (
                        data.count(b"\n"),
                        len(data.split()),
                        len(data),
                    )
                    self.assertEqual(len(expected), 3)

                    pipe_result = run_cli(data=data)
                    self.assert_success(pipe_result, expected)

                    file.write_bytes(data)
                    file_result = run_cli(str(file))
                    self.assert_success(file_result, expected)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(f"Usage: python3 {sys.argv[0]} /path/to/streamwc [-v]")

    BINARY = Path(sys.argv.pop(1)).resolve()
    if not BINARY.is_file() or not os.access(BINARY, os.X_OK):
        sys.exit(f"Executable not found or is not executable: {BINARY}")

    # Remaining command-line arguments belong to unittest (for example -v).
    unittest.main()
