"""NEXUSWAVE-HMI-LOCAL - the reader of the task stacks, on a made-up disassembly.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
"""
import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("check_task_stacks", ROOT / "tools" / "check_task_stacks.py")
CHECK = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CHECK)


def function(address, name, *instructions):
    lines = [f"{address:08x} <{name}>:"]
    lines += [f"{address + 2 * i:8x}:\t0000\t{op}\t{args}" for i, (op, args) in enumerate(instructions)]
    return "\n".join(lines) + "\n"


LISTING = (
    function(0x100, "app_main", ("addi", "sp,sp,-96"), ("jal", "200 <deep>"), ("jalr", "a5"))
    + function(0x200, "deep", ("lui", "t0,0x2"), ("sub", "sp,sp,t0"), ("jal", "300 <leaf(int)>"), ("j", "100 <app_main>"))
    + function(0x300, "leaf(int)", ("addi", "sp,sp,-32"))
    + function(0x400, "callback()", ("addi", "sp,sp,-512"))
    + function(0x500, "sized_while_running", ("lui", "a4,0x80000"), ("mv", "a4,a0"), ("sub", "sp,sp,a4"))
)


class ReaderTest(unittest.TestCase):
    def test_frames_and_calls(self):
        names, frames, calls = CHECK.parse(LISTING)
        self.assertEqual(frames[0x100], 96)
        self.assertEqual(frames[0x200], 8192)
        self.assertEqual(frames[0x500], 0)   # a size known only while running is not guessed
        self.assertEqual(calls[0x100], {0x200})
        self.assertEqual(names[0x300], "leaf(int)")

    def test_the_deepest_path_counts_a_recursion_once(self):
        _, frames, calls = CHECK.parse(LISTING)
        self.assertEqual(CHECK.depths(frames, calls)(0x100)[0], 96 + 8192 + 32)

    def test_a_task_over_its_limit_fails(self):
        tasks = {"main": (("sdkconfig", "STACK"), r"^app_main$", [r"^callback\("])}
        lines, failures = CHECK.report(LISTING, {"STACK": "16384"}, tasks)
        self.assertEqual(failures, 0, lines)
        lines, failures = CHECK.report(LISTING, {"STACK": "12000"}, tasks)
        self.assertEqual(failures, 1, lines)

    def test_a_task_whose_entry_is_gone_fails(self):
        _, failures = CHECK.report(LISTING, {"STACK": "16384"}, {"gone": (("sdkconfig", "STACK"), r"^nothing$", [])})
        self.assertEqual(failures, 1)

    def test_the_sizes_are_read_from_the_sources(self):
        for name, (where, _, _) in CHECK.TASKS.items():
            if where[0] != "sdkconfig":
                self.assertGreaterEqual(CHECK.stack_size(where, {}), 8192, name)


if __name__ == "__main__":
    unittest.main()
