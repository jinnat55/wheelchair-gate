# Wheelchair Gate

A small safety layer for a power wheelchair, built on **QNX 8.0**. It sits between the joystick and the
motor and makes sure the chair never moves unless the user's input has been checked, fresh and sane,
even when other software misbehaves.

> **Not a medical device.** The joystick and the motor are simulated QNX processes. Nothing here is
> certified or intended for use with a real wheelchair. Results are pass/fail behaviour, not performance
> benchmarks (QNX's license does not allow publishing performance comparisons).

## Why

In 2025 the FDA classified a recall of mo-Vis R-net wheelchair joysticks as **Class I** (most serious).
Per the FDA record, devices with firmware 2.3 or lower "may experience timing variations between
software tasks, which could result in skipping the necessary neutral check and the wheelchair producing
unintended movement upon power-up when the joystick is out of neutral."
([FDA notice](https://www.fda.gov/medical-devices/medical-device-recalls/electrical-wheelchair-component-correction-mo-vis-bvba-issues-correction-r-net-joysticks-due))

Wheelchair Gate shows one way to design against that class of fault: keep the safety decision in a
separate, isolated process and make the motor refuse to move without a fresh permit.

This repository does **not** claim anything about any vendor's code. The "conventional design" used for
comparison is a modelled single-process controller (`qnx/wc_naive.c`).

## How it works

```
wc_joy      simulated joystick service (name: wc_joy)
wc_safety   state machine, 100 Hz:  BOOT -> CHECK -> ARMED / BLOCKED / FAULT
              - power-up with stick out of neutral  -> BLOCKED
              - neutral held 500 ms                 -> ARMED
              - joystick data older than 100 ms     -> FAULT
              sends the gate a PERMIT valid for 50 ms; never touches the motor
wc_motor    the gate + simulated motor (name: wc_motor, device /dev/wc/state)
              - output is 0 unless a permit is fresh
              - NaN / out-of-range commands are rejected
              - a 10 ms timer pulse zeroes the output when the permit expires
wc_drive    user-side controller, forwards the stick to the gate every 20 ms
wc_super    supervisor: restarts wc_safety if it dies (it restarts in BOOT)
wc_naive    modelled single-process baseline for comparison
wc_ctl      test tool (move stick, send raw commands, write scenario markers)
```

The decision logic is in `core/` (portable C, no OS calls). It is unit-tested on a normal computer and
linked unchanged into the QNX programs.

### QNX features used

`name_attach/name_open`, `MsgSend/MsgReceive/MsgReply`, `TimerTimeout` on every send, timer pulses
(`SIGEV_PULSE`), a resource manager (`/dev/wc/state`), `SCHED_FIFO` priorities, `posix_spawn` supervision.

## Scenarios

| | Situation | Conventional (modelled) | Wheelchair Gate |
|---|---|---|---|
| S1 | Stick pushed at power-up | moves | BLOCKED until neutral for 500 ms |
| S2 | Safety process killed | n/a | permit expires, motor 0, restart stays BLOCKED |
| S3 | NaN / out-of-range commands | n/a | rejected |
| S4 | Joystick service stops | keeps last command | stale after 100 ms -> FAULT, motor 0 |

## Build and run

1. Host unit tests (any computer with gcc): `make -C core test`
2. Build for QNX (SDP 8.0 environment sourced): `scripts/build_qnx.sh` (Linux/WSL) or `scripts\build.bat` (Windows).
3. Copy `qnx/bin/*` and `scripts/run_scenarios.sh` to the QNX target and run `sh run_scenarios.sh`.
   It writes `/tmp/wc_run.jsonl`; `cat /dev/wc/state` shows the live gate state.
4. Replay in the browser: `python3 tools/jsonl2js.py wc_run.jsonl web/data/qnx_run.js` then serve `web/`
   (`python3 -m http.server`) and open `index.html`. The badge says **REAL QNX 8.0 RUN** only when
   `qnx_run.js` holds a real log; otherwise it says **HOST SIMULATION**.

Step by step: [docs/CODELAB.md](docs/CODELAB.md). Windows setup: [docs/BUILD_QNX_WINDOWS.md](docs/BUILD_QNX_WINDOWS.md).

## Layout

```
core/    portable decision logic + unit tests
qnx/     QNX 8.0 programs and Makefile
sim/     host simulation that writes placeholder data (not QNX)
scripts/ build and scenario scripts
web/     3D replay dashboard (three.js)
tools/   log converter, demo video builder
docs/    codelab, Windows setup, demo script, Devpost text
```

## Honest limits

- Hardware is simulated; real motor controllers add failure modes not modelled here.
- A software gate is one layer; real chairs also need independent hardware safeguards.
- Timing under QEMU is not real-time evidence, so no latency figures are given.
- AI coding assistants were used to write much of this code; The portable core has unit tests; the QNX programs are exercised by `scripts/run_scenarios.sh`.

License: MIT.

## Verified on QNX 8.0

All seven programs were built with `qcc` from QNX SDP 8.0 and run on a QNX 8.0.0 x86_64 image (booted under QEMU/KVM). Raw output: `logs/qnx_run.jsonl`, `logs/qnx_uname.txt`. The demo page replays that log. The joystick and motor are simulated; this is not a medical device. No performance figures are published.
