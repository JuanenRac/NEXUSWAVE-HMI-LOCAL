#!/usr/bin/env python3
"""NEXUSWAVE-HMI-LOCAL - measures the stack each task of the built firmware needs and fails when a task comes close to its stack.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

    python3 tools/check_task_stacks.py <objdump> <program.elf> <sdkconfig>

It reads the disassembly: the bytes each function takes on entry and who calls whom, and adds them along the deepest path of each task. A call through a pointer
(a callback of LVGL, a std::function) does not show in the disassembly, so the functions a task reaches that way are named below and counted on top of its entry.
The figure is a floor, not a proof: a share of each stack stays free for what cannot be seen and for the registers an interrupt saves on it.
"""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# The share of a stack the measured path may take.
LIMIT = 0.70

# Instructions that read their first register and do not write it.
STORES = {"sb", "sh", "sw", "fsw", "fsd", "beq", "bne", "blt", "bge", "bltu", "bgeu", "beqz", "bnez", "bltz", "bgez", "blez", "bgtz"}

HEAD = re.compile(r"^([0-9a-f]+) <(.*)>:$")
TARGET = re.compile(r"\b([0-9a-f]+) <.*>\s*$")

# task: (where its stack size is written, the entry of the task, what it reaches only through a pointer)
TASKS = {
    "main": (("sdkconfig", "CONFIG_ESP_MAIN_TASK_STACK_SIZE"), r"^app_main$", [r"::flex_update\(", r"^flex_update$", r"::keyboard_", r"^lv_keyboard_constructor", r"^decoder_open$", r"^decoder_info$"]),
    "taskLVGL": (("main/board.c", r"port\.task_stack = (\d+)"), r"lvgl_port_task",
                 [r"::refresh\(", r"animate_meters", r"::on_click\(", r"paint_meter", r"::on_field\(", r"^flex_update$", r"stage_tick"]),
    "work": (("main/app_main.cpp", r'xTaskCreate\(worker, "work", (\d+)'), r"::worker\(", [r"_Function_handler<.*>::_M_invoke\(", r"card_export_job", r"card_import_job"]),
    "server": (("main/app_main.cpp", r'xTaskCreate\(server_task, "server", (\d+)'), r"::server_task\(", [r"::on_header\("]),
    "meters": (("main/app_main.cpp", r'xTaskCreate\(meter_task, "meters", (\d+)'), r"::meter_task\(", [r"::on_header\("]),
    "listen": (("main/app_main.cpp", r'xTaskCreate\(listen_task, "listen", (\d+)'), r"::listen_task\(", [r"::on_piece_header\("]),
    "httpd": (("main/upload_server.cpp", r"config\.stack_size = (\d+)"), r"^httpd_thread$", [r"upload::.*::receive\(", r"upload::.*::page\("]),
}


def parse(listing: str) -> tuple[dict[int, str], dict[int, int], dict[int, set[int]]]:
    """Of the disassembly: the name of each function, the bytes it takes on entry and the functions it calls directly."""
    names: dict[int, str] = {}
    frames: dict[int, int] = {}
    calls: dict[int, set[int]] = {}
    here = None
    registers: dict[str, int] = {}
    for line in listing.splitlines():
        head = HEAD.match(line)
        if head:
            here = int(head.group(1), 16)
            names[here], frames[here], calls[here], registers = head.group(2), 0, set(), {}
            continue
        parts = line.split("\t")
        if here is None or len(parts) < 3:
            continue
        op = parts[2].strip()
        rest = parts[3] if len(parts) > 3 else ""
        args = rest.split("#")[0].strip().split(",")
        if op in ("add", "addi", "addi16sp", "c.addi16sp", "c.addi") and args[0] == "sp":
            if args[-1].startswith("-") and args[-1][1:].isdigit():
                frames[here] += int(args[-1][1:])
            elif len(args) == 3 and registers.get(args[2], 0) < 0:
                frames[here] -= registers[args[2]]
        elif op == "sub" and len(args) == 3 and args[0] == "sp":
            # a size held in a register counts only when it is a constant; an array sized while running (alloca) cannot be read here
            frames[here] += max(0, registers.get(args[2], 0))
        elif op == "lui" and len(args) == 2:
            value = int(args[1], 0) << 12
            registers[args[0]] = value - (1 << 32) if value >= 1 << 31 else value
        elif op == "li" and len(args) == 2 and re.fullmatch(r"-?\d+", args[1]):
            registers[args[0]] = int(args[1])
        elif op in ("add", "addi") and len(args) == 3 and args[0] == args[1] and args[0] in registers and re.fullmatch(r"-?\d+", args[2]):
            registers[args[0]] += int(args[2])
        elif op in ("j", "jal", "jalr", "call", "tail", "c.j", "c.jal"):
            found = TARGET.search(rest)
            if found:
                calls[here].add(int(found.group(1), 16))   # a jump inside a function is not the start of one and drops out below
            if op in ("jal", "jalr", "call", "c.jal"):
                registers = {}   # what a register held is gone after a call
        elif args[0] in registers and op not in STORES:
            del registers[args[0]]   # written by something else: no longer the constant it was
    for address in calls:
        calls[address] = {to for to in calls[address] if to in names and to != address}
    return names, frames, calls


def depths(frames: dict[int, int], calls: dict[int, set[int]]):
    """A function of one address: the bytes of the deepest path that starts there and the path itself. A recursion counts once."""
    known: dict[int, tuple[int, tuple[int, ...]]] = {}

    def visit(start: int) -> tuple[int, tuple[int, ...]]:
        stack, active = [(start, iter(sorted(calls[start])))], {start}
        while stack:
            address, pending = stack[-1]
            for child in pending:
                if child not in known and child not in active:
                    stack.append((child, iter(sorted(calls[child]))))
                    active.add(child)
                    break
            else:
                stack.pop()
                active.discard(address)
                best = max((known[c] for c in calls[address] if c in known), default=(0, ()), key=lambda found: found[0])
                known[address] = (frames[address] + best[0], (address,) + best[1])
        return known[start]

    return lambda address: known.get(address) or visit(address)


def stack_size(where: tuple[str, str], config: dict[str, str]) -> int:
    source, key = where
    if source == "sdkconfig":
        return int(config[key])
    found = re.search(key, (ROOT / source).read_text(encoding="utf-8"))
    if not found:
        raise SystemExit(f"FAIL the size of a stack is not where it was: {source} {key}")
    return int(found.group(1))


def report(listing: str, config: dict[str, str], tasks=None, limit: float = LIMIT) -> tuple[list[str], int]:
    names, frames, calls = parse(listing)
    deepest = depths(frames, calls)
    lines, failures = [], 0
    for task, (where, entry, indirect) in (tasks or TASKS).items():
        size = stack_size(where, config)
        entries = [a for a, name in names.items() if re.search(entry, name)]
        if not entries:
            lines.append(f"FAIL task {task}: its entry {entry} is not in the program")
            failures += 1
            continue
        own, path = max((deepest(a) for a in entries), key=lambda found: found[0])
        reached = [deepest(a) for a, name in names.items() if any(re.search(pattern, name) for pattern in indirect)]
        extra, extra_path = max(reached, default=(0, ()), key=lambda found: found[0])
        total = own + extra
        ok = total <= int(size * limit)
        failures += 0 if ok else 1
        lines.append(f"{'ok  ' if ok else 'FAIL'} task {task}: {total} of {size} bytes ({own} direct, {extra} through a pointer; limit {int(size * limit)})")
        for address in path + extra_path:
            if frames[address] >= 256:
                lines.append(f"       {frames[address]:6d}  {names[address][:150]}")
    biggest = sorted(frames, key=frames.get, reverse=True)[:12]
    lines.append("largest frames:")
    lines += [f"       {frames[a]:6d}  {names[a][:150]}" for a in biggest]
    return lines, failures


def main() -> int:
    if len(sys.argv) != 4:
        print(__doc__)
        return 2
    objdump, elf, config_path = sys.argv[1:4]
    listing = subprocess.run([objdump, "-d", "-C", elf], capture_output=True, text=True, errors="replace", check=True).stdout
    with open(config_path, encoding="utf-8") as handle:
        config = dict(line.strip().split("=", 1) for line in handle if line.startswith("CONFIG_") and "=" in line)
    lines, failures = report(listing, config)
    print("\n".join(lines))
    print(f"STACKS={'FAIL' if failures else 'PASS'}")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
