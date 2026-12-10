"""Verify original dispatcher control flow, with ALL called functions stubbed.

This is a structural oracle, not a simulation or original-runtime observation.
Requires optional pefile and Unicorn. Output belongs under ignored work/.
"""

import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EIP, UC_X86_REG_ESP

HASH = "4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0"
ENTRY, END = 0x40eb0f, 0x40f0be
STACK, STOP = 0x2008000, 0x200f000
COUNTERS, ACCOUNTS = 0x2001000, 0x2002000

# Only these callees pop root arguments themselves; all other root calls are
# cdecl/no-argument. Their arithmetic, mutations, UI and return behavior are NOT
# executed. Constructor EAX is supplied only as the harmless original this pointer.
CALLEE_POP = {0x467a2b: 4, 0x46f3fd: 8, 0x497662: 12}


def u32(cpu, address):
    return struct.unpack("<I", cpu.mem_read(address, 4))[0]


def put(cpu, address, value, width=4):
    cpu.mem_write(address, int(value & ((1 << (8 * width)) - 1)).to_bytes(width, "little"))


def resolve(pe, target):
    for _ in range(8):
        code = pe.get_data(target - 0x400000, 5)
        if code[:1] != b"\xe9":
            return target
        target += 5 + struct.unpack("<i", code[1:5])[0]
    raise RuntimeError("jump-thunk depth exceeded")


def machine(pe, before, **fields):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0, 0x1000)  # dispatcher's FS:[0] exception-frame bookkeeping
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    for offset in range(0, 36, 4):
        put(cpu, COUNTERS + offset, 0x12345678)
    defaults = {
        0x4b3a04: before, 0x4b3028: COUNTERS, 0x4b50cc: ACCOUNTS,
        0x4b6b44: 0, 0x4b392c: 0, 0x4b3fd0: 0, 0x4b3c10: 0,
        0x4b3674: 0, 0x4b3944: 0, 0x4b3044: 967006, 0x4b50e8: 0,
    }
    for address, value in defaults.items():
        put(cpu, address, value)
    cpu.mem_write(0x4b551c, bytes(0x30))  # explicit scenario-goal/timeout inputs
    names = {
        "annual_interval": 0x4b6b44, "budget_latch": 0x4b392c,
        "newspaper": 0x4b3fd0, "milestone": 0x4b3c10,
        "population": 0x4b3674, "scenario": 0x4b3944,
        "treasury": 0x4b3044, "goal_countdown": 0x4b551c,
    }
    for name, value in fields.items():
        put(cpu, names[name], value, 2 if name in ("milestone", "goal_countdown") else 4)
    return cpu


def step(cpu, pe):
    calls = []

    def hook(machine, address, size, data):
        if not ENTRY <= address < END:
            raise RuntimeError(f"dispatcher escaped to {address:08X}")
        opcode = bytes(machine.mem_read(address, size))
        if opcode[:1] == b"\xe8":
            target = resolve(pe, address + 5 + struct.unpack("<i", opcode[1:5])[0])
            esp = machine.reg_read(UC_X86_REG_ESP)
            calls.append({"site": f"{address:08X}", "target": f"{target:08X}",
                          "stack_args": [u32(machine, esp), u32(machine, esp + 4)],
                          "ecx": f"{machine.reg_read(UC_X86_REG_ECX):08X}"})
            if target == 0x467a2b:
                machine.reg_write(UC_X86_REG_EAX, machine.reg_read(UC_X86_REG_ECX))
            machine.reg_write(UC_X86_REG_ESP, esp + CALLEE_POP.get(target, 0))
            machine.reg_write(UC_X86_REG_EIP, address + 5)
        elif opcode[:1] == b"\xff" and opcode[1] & 0x38 == 0x10:
            raise RuntimeError("unexpected indirect call in dispatcher")

    handle = cpu.hook_add(UC_HOOK_CODE, hook)
    before = u32(cpu, 0x4b3a04)
    cpu.mem_write(STACK, struct.pack("<I", STOP))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(ENTRY, STOP, count=10000)
    cpu.hook_del(handle)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP:
        raise RuntimeError("dispatcher exceeded instruction bound")
    return {"before": before, "after": u32(cpu, 0x4b3a04),
            "month": int.from_bytes(cpu.mem_read(0x4b3c1c, 2), "little"),
            "season": int.from_bytes(cpu.mem_read(0x4b3fe8, 2), "little"),
            "elapsed_years": int.from_bytes(cpu.mem_read(0x4b3c20, 2), "little"),
            "calls": calls}


def targets(trace):
    return [call["target"] for call in trace["calls"]]


def main(exe, output):
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH:
        raise ValueError("expected original Win95 simdemo.exe SHA-256")
    pe = pefile.PE(data=payload)
    cpu = machine(pe, 9610)
    cycle = [step(cpu, pe) for _ in range(25)]
    expected = {
        0: ["004091CB", "00463EEC"], 1: ["00458117"], 2: ["0045AD35"],
        19: ["00449DD0"], 20: ["00454F2E"],
        21: ["00458959", "00459429", "0040F3DC"], 22: [],
        23: ["00497662", "0040FE18", "0040FE2D", "0040FE42"],
        24: ["00407FB7", "0040FE03", "0040FE57", "004623EE"],
    }
    for index, trace in enumerate(cycle):
        phase = trace["after"] % 25
        assert trace["after"] == 9611 + index
        assert trace["month"] == ([0] * 14 + [1] * 11)[index]
        assert trace["season"] == 0 and trace["elapsed_years"] == 32
        if 3 <= phase <= 18:
            assert targets(trace) == ["00429D26"]
            assert trace["calls"][0]["stack_args"] == [(phase - 3) // 4, (phase - 3) % 4]
        else:
            assert targets(trace) == expected[phase], trace
    assert [u32(cpu, COUNTERS + i * 4) for i in range(8)] == [0] * 8
    assert u32(cpu, COUNTERS + 32) == 0x12345678

    cases = {}
    for label, before, fields, wanted in (
        ("january-interval-3", 9899, {"annual_interval": 3}, ["0042727E", "004091CB", "00463EEC"]),
        ("january-interval-2", 9899, {"annual_interval": 2}, ["004091CB", "00463EEC"]),
        ("january-interval-disabled", 9899, {}, ["004091CB", "00463EEC"]),
        ("january-interval-negative", 9899, {"annual_interval": -1}, ["004091CB", "00463EEC"]),
        ("eligible-year-non-january", 9924, {"annual_interval": 3}, ["004091CB", "00463EEC"]),
        ("eligible-year-january-midphase", 9900, {"annual_interval": 3}, ["00458117"]),
        ("budget-latch", 9624, {"budget_latch": 1}, ["004091CB", "00463C4E", "00463EEC"]),
        ("april-newspaper", 9674, {"newspaper": 1}, ["004091CB", "00463EEC", "00467A2B", "00470B2E", "0040ECB7"]),
        ("august-newspaper", 9774, {"newspaper": 1}, ["004091CB", "00463EEC", "00467A2B", "00470B2E", "0040ECB7"]),
        ("march-no-newspaper", 9649, {"newspaper": 1}, ["004091CB", "00463EEC"]),
        ("april-disabled", 9674, {}, ["004091CB", "00463EEC"]),
        ("treasury-at-threshold", 9621, {"treasury": -100000}, []),
        ("treasury-below-threshold", 9621, {"treasury": -100001}, ["0040FE6C"]),
        ("scenario-goals-met", 9621, {"scenario": 1}, ["0040FE6C"]),
        ("scenario-time-remaining", 9621, {"scenario": 1, "treasury": -1, "goal_countdown": 2}, []),
        ("scenario-time-exhausted", 9621, {"scenario": 1, "treasury": -1, "goal_countdown": 1}, ["0040FE6C"]),
        ("milestone-at-threshold", 9621, {"population": 2000}, []),
        ("milestone-first", 9621, {"population": 2001}, ["0046F3FD", "0046B500", "004771C6", "004353DD", "0045A5E2", "004771C6", "0046F3FD"]),
        ("milestone-fourth", 9621, {"milestone": 3, "population": 60001}, ["0046F3FD", "0046B500", "004771C6", "0040F806", "0045A5E2", "004771C6", "0046F3FD"]),
        ("milestone-fifth", 9621, {"milestone": 4, "population": 90001}, ["0046F3FD", "0046B500", "004771C6", "004353DD", "0045A5E2", "004771C6", "0046F3FD"]),
    ):
        trace = step(machine(pe, before, **fields), pe)
        assert targets(trace) == wanted, (label, trace)
        calendar = {
            9899: (9900, 0, 0, 33), 9924: (9925, 1, 0, 33),
            9900: (9901, 0, 0, 33), 9624: (9625, 1, 0, 32),
            9674: (9675, 3, 1, 32), 9774: (9775, 7, 2, 32),
            9649: (9650, 2, 1, 32), 9621: (9622, 0, 0, 32),
        }[before]
        assert tuple(trace[key] for key in ("after", "month", "season", "elapsed_years")) == calendar
        cases[label] = {"inputs": fields, "trace": trace}
    assert cases["scenario-goals-met"]["trace"]["calls"][0]["stack_args"][0] == 1
    assert cases["scenario-time-exhausted"]["trace"]["calls"][0]["stack_args"][0] == 0
    assert cases["treasury-below-threshold"]["trace"]["calls"][0]["stack_args"][0] == 2
    result = {"binary_sha256": HASH,
              "scope": "original dispatcher instructions only; ALL callees stubbed; not a simulation/runtime capture",
              "cycle": cycle, "guard_cases": cases}
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"Verified 25 original dispatcher phases and {len(cases)} guard cases; wrote {output}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    main(args.exe, args.out)
