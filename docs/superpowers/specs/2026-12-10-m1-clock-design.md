# M1 Task 1: simulation clock and random state

Date: 2026-12-10. The user approved the core-first scope in this chat.

## Scope

Build an MFC-free simulation clock and explicit random state. Load calendar and
speed from the existing raw MISC chunk, preserve the original 25-step month,
and reproduce the gameplay heartbeat gate. Keep the runnable M0 unchanged.
Live MFC scheduling, city mutation passes, utility networks, budget and growth
belong to subsequent M1 tasks. A calendar step alone does not simulate a city.

## Evidence and behavior

The original `simdemo.exe` remains the specification. Read-only Ghidra output
and Capstone disassembly establish these addresses:

| Address | Behavior |
|---|---|
| `0042812B` | MISC reader: version `0x122`, base year at word 3, elapsed steps at word 4; speed at word 1019 after the fixed-length loops. Words are big-endian on disk. |
| `0040EB0F` | Increment elapsed steps, then dispatch phase `steps % 25`; month `(steps / 25) % 12`, elapsed years `steps / 300`, season `((month + 1) % 12) / 3`. |
| `004091CB` | Display year = base year + elapsed years. |
| `00405FF3`, `00408074` | Timer initialization requests 200 ms period/resolution; multimedia timer falls back to SetTimer. |
| `00407D41`–`00407D96` | Heartbeat phase modulo 8: Turtle due every 4 beats, Llama every 2, Cheetah and Swallow every beat. |
| `004763A6` | Pause (speed 1) blocks simulation; due flag coalesces; consuming a step clears it except at speed 5, which stays due for idle processing. |
| `0040B394`–`0040B49B` | Speed commands write Pause=1, Turtle=2, Llama=3, Cheetah=4, Swallow=5. |
| `0046F4CB`, `0046F4DD` | Game seed and LCG: uint32 wrap, multiplier `0x41C64E6D`, increment `0x3039`, high 15 bits modulo positive signed-short bound. |
| `00479D15` | CRT random: separate uint32 state, multiplier `0x343FD`, increment `0x269EC3`, high 15 bits. |
| `0046F50D`, `0046F51F`, `0046F554`, `0046F582`, `0046F5DE` | Separate feedback state: shift low 16 bits left, xor `0x1BF5` if old bit 15 set; bounded and low-bit outputs share this state. |

The paused original still raises its due flag every eighth heartbeat. The core
preserves that pending flag but never advances while paused. Speed changes do
not reset heartbeat phase or discard pending work. Only ordinary gameplay mode
is covered: the disaster-mode extra gate is deferred with disaster integration.

## Interface and ownership

`sim/SimulationClock` owns base year, uint32 elapsed steps, speed, heartbeat
phase and pending flag. It exposes Load(MISC through CityModel), Heartbeat,
SetSpeed, TryStep, and read-only calendar/phase accessors. TryStep returns
whether exactly one step advanced. Caller code dispatches future city passes
using the resulting phase. No wall-clock reads, UI, callbacks or global state.

Load validates version, nonnegative signed-32 step range, nonnegative signed-16
base year, and speed 1..5 before replacing the current clock. Failure preserves
the clock and reports a descriptive string. Loading resets transient heartbeat
state. Counter exhaustion refuses further steps instead of signed overflow.
Construction and successful loading start heartbeat phase at zero with no
pending step. Invalid SetSpeed values throw `std::invalid_argument` and preserve
all state. A fresh Llama clock becomes due on its second heartbeat.

`sim/Random` owns independent game, CRT and feedback states. Explicit seed/state
construction and state access permit deterministic replay and resumption. Game
and feedback bounded calls accept 1..32767; invalid bounds throw
`std::invalid_argument` before consuming state. The reconstruction deliberately
rejects invalid division inputs instead of reproducing a divide fault. Feedback
zero is retained as an absorbing state, as in the original. This is not a claim
that the original city file persists all random state or that full-city replay
is already implemented.

## Acceptance and verification

- Unit tests cover month/year/season boundaries, all five speeds, paused pending
  work, heartbeat phase retention, coalescing, Swallow repeated consumption,
  invalid MISC preserving state, and step exhaustion.
- Random tests use fixed outputs from emulated original x86 routines, including
  wraparound and feedback high-bit cases; interleaving does not couple streams.
- Golden test loads the supplied demo: base year 1950, steps 9610, January 1982,
  phase 10, speed Cheetah (4), then crosses calendar boundaries deterministically.
- Debug and Release builds and all existing M0 tests remain passing. No original
  asset data is added to source control.

## Alternatives and limits

Core-first was chosen over wiring the MFC idle loop immediately. It gives a
headless contract for subsequent simulation passes without presenting an
advancing calendar as a working simulation. A generic scheduler or global CRT
rand would add unnecessary machinery or couple independent streams.

This task does not establish full simulation parity, wall-time catch-up behavior,
application pause accelerators, date UI, save writing or random call order for
unimplemented passes.
